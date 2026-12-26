#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <numeric>
#include <random>
#include <utility>

namespace noise{
// Gradient noise in 1 to 8 dimensions, single precision.
//
// Output
//   - Always in [0, 1], following the range documented for p5.js noise():
//     https://p5js.org/reference/p5/noise/
//     Only the range matches. Values for a given seed and position are NOT
//     the same as p5.js produces.
//   - 0.5 at every integer lattice point, and for NaN or infinite input.
//   - Repeats every 256 units along each axis.
//
// Precision
//   Detail gets coarser as |coordinate| grows. From 2^23 (about 8.4 million)
//   a float has no fractional part, so the noise there is always 0.5.
//
// Compatibility
//   Output for a given seed differs from the earlier version of this class,
//   which used std::shuffle and axis-aligned gradients. Regenerate any stored
//   reference values or seed-dependent content.
template <std::size_t Dimensions> class PerlinNoise {
    static_assert(Dimensions >= 1 && Dimensions <= 8,
        "Dimensions must be between 1 and 8");

public:
    explicit PerlinNoise(std::uint32_t seed = 0) {
        std::iota(permutation_.begin(), permutation_.begin() + 256,
            std::uint8_t{ 0 });

        // Issue: seeds now reproduce across standard libraries.
        // Problem: std::mt19937 has a fully specified output sequence, but the way
        //   std::shuffle consumes it is implementation-defined, so one seed could
        //   give different tables on different toolchains.
        // Fix: an explicit Fisher-Yates shuffle that uses only the raw generator
        //   output.
        // Note: `% (i + 1)` has a very small modulo bias (range <= 256 against
        //   2^32 generator values), which is negligible for noise.
        std::mt19937 generator(seed);
        for (std::size_t i = 255; i > 0; --i)
            std::swap(permutation_[i], permutation_[generator() % (i + 1)]);

        // The second copy lets `hash + cell + 1` (at most 511) index the table
        // without masking.
        std::copy_n(permutation_.begin(), 256, permutation_.begin() + 256);
    }

    float noise(const std::array<float, Dimensions>& point) const {
        std::array<int, Dimensions> cell{};
        std::array<float, Dimensions> fraction{};
        std::array<float, Dimensions> weights{};

        for (std::size_t d = 0; d < Dimensions; ++d) {
            // Issue (part 1): reject non-finite input in all builds.
            // Problem: the old assert() vanished under -DNDEBUG, and NaN or infinity
            //   then reached a float-to-integer cast, which is undefined behavior.
            // Fix: return the midpoint 0.5, which keeps the [0, 1] guarantee.
            //   Validate at the call site if bad input must be detected.
            // Note: flags such as -ffast-math let the compiler assume this check
            //   never fires. Do not build with them if input may be non-finite.
            if (!std::isfinite(point[d]))
                return 0.5f;

            const float floored = std::floor(point[d]);

            // Issue (part 2): accept any finite coordinate.
            // Problem: casting `floored` to std::int64_t is also undefined when the
            //   value is finite but out of range (for example 1e20f).
            // Fix: reduce to [0, 255] while still in floating point, then cast.
            //   Negative values wrap correctly: -1 becomes 255.
            const float wrapped = floored - 256.0f * std::floor(floored / 256.0f);
            cell[d] = static_cast<int>(wrapped);

            // For a tiny negative coordinate this can round up to exactly 1.0f.
            // That is harmless: it evaluates the shared face of the next cell.
            fraction[d] = point[d] - floored;
            weights[d] = fade(fraction[d]);
        }

        // Map the signed gradient noise from [-kBound, kBound] to [0, 1].
        const float raw = evalDimension<0>(0, 0, cell, fraction, weights);
        return std::clamp(0.5f + 0.5f * (raw / kBound), 0.0f, 1.0f);
    }

    // Convenience overload: exactly one argument per dimension, each
    // convertible to float. Wider types such as double are narrowed.
    template <typename... Args>
        requires(sizeof...(Args) == Dimensions &&
    (std::convertible_to<Args, float> && ...))
        float noise(Args... coordinates) const {
        return noise(
            std::array<float, Dimensions>{static_cast<float>(coordinates)...});
    }

private:
    // Largest expected magnitude of the signed noise.
    //   1D-3D: true upper bounds over every possible gradient assignment
    //          (0.5, 1.0, and 1.0364 rounded up), so the clamp only absorbs
    //          floating-point rounding.
    //   4D-8D: an empirical value above the largest sample seen (about 1.26).
    //          The theoretical bound is much larger and would squeeze results
    //          toward 0.5, so a rare extreme may be clamped instead.
    static constexpr float kBound = Dimensions == 1 ? 0.5f
        : Dimensions == 2 ? 1.0f
        : Dimensions == 3 ? 1.0365f
        : 1.3f;

    // Values 0..255, shuffled, then repeated.
    std::array<std::uint8_t, 512> permutation_{};

    // Walks the lattice corners as a binary tree, one dimension per level, so
    // corners with a common prefix share their hash lookups. Bit d of
    // `cornerBits` is the corner's offset (0 or 1) along axis d.
    template <std::size_t Dim>
    float evalDimension(int hash, std::size_t cornerBits,
        const std::array<int, Dimensions>& cell,
        const std::array<float, Dimensions>& fraction,
        const std::array<float, Dimensions>& weights) const {
        if constexpr (Dim == Dimensions) {
            // Issue: reduced grid artifacts.
            // Problem: each gradient had a single non-zero component (+-x, +-y,
            //   ...). In 2D that is only four directions, and some cells were
            //   constant along one axis, which can show as streaks.
            // Fix: gradients combine several axes, each component being +1 or -1.
            //     1D, 2D: every axis is used (2D gives the four diagonals).
            //     3D-8D:  one axis, chosen by the hash, is left out (3D gives the
            //             12 cube-edge directions of Ken Perlin's improved noise).
            //   The signs come from a second table lookup, so that all 8 sign bits
            //   are available and are not tied directly to the skipped-axis choice.
            // Cost: up to D additions per corner instead of one subtraction, plus
            //   one lookup. Benchmark if this is on a hot path.
            const unsigned signs = permutation_[static_cast<std::size_t>(hash)];
            const std::size_t skip =
                Dimensions > 2 ? static_cast<std::size_t>(hash) % Dimensions
                : Dimensions; // Dimensions means "skip nothing"

            // Dot product of the gradient with the vector from corner to point.
            float dot = 0.0f;
            for (std::size_t d = 0; d < Dimensions; ++d) {
                if (d == skip)
                    continue;
                const float delta =
                    fraction[d] - static_cast<float>((cornerBits >> d) & 1);
                dot += ((signs >> d) & 1) ? -delta : delta;
            }
            return dot;
        }
        else {
            const int baseIndex = hash + cell[Dim];
            const int hash0 = permutation_[static_cast<std::size_t>(baseIndex)];
            const int hash1 = permutation_[static_cast<std::size_t>(baseIndex + 1)];

            const float v0 =
                evalDimension<Dim + 1>(hash0, cornerBits, cell, fraction, weights);
            const float v1 = evalDimension<Dim + 1>(
                hash1, cornerBits | (std::size_t{ 1 } << Dim), cell, fraction, weights);

            // Define USE_LERP for all translation units or for none. Mixing the two
            // violates the one-definition rule.
#ifdef USE_LERP
            return std::lerp(v0, v1, weights[Dim]);
#else
            return v0 + weights[Dim] * (v1 - v0);
#endif
        }
    }

    // Quintic fade 6t^5 - 15t^4 + 10t^3: first and second derivatives are zero
    // at t = 0 and t = 1, which hides the seams between cells.
    static constexpr float fade(float t) {
        return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
    }
};

// maps a value from one range to another, e.g. map(0.5, 0, 1, 0, 10) = 5
inline float map(float v, float inLo, float inHi, float outLo, float outHi) {
    const float t = (v - inLo) / (inHi - inLo);   // requires inHi != inLo
    return outLo + t * (outHi - outLo);
}

template <std::size_t Dimensions> 
inline float fbm(noise::PerlinNoise<Dimensions>& perlin, float x, float y) {
	float sum = 0.0f, total = 0.0f;
	float amplitude = 0.5f, frequency = 1.0f;

	for (int octave = 0; octave < 4; ++octave) {
		// The offset keeps the layers' grid points from lining up.
		const float shift = 17.3f * octave;
		sum += amplitude * perlin.noise(x * frequency + shift,
			y * frequency + shift);
		total += amplitude;
		amplitude *= 0.5f;
		frequency *= 2.0f;
	}
	return sum / total; // stays in [0, 1]
}

} // namespace noise

#ifdef TEST_MAIN
int main() {
    PerlinNoise<2> noise2D(42);
    PerlinNoise<3> noise3D(42);

    std::cout << "2D sample: " << noise2D.noise(1.2f, 3.4f) << '\n';
    std::cout << "3D sample: " << noise3D.noise(1.2f, 3.4f, 5.6f) << '\n';
    std::cout << "2D array sample: "
        << noise2D.noise(std::array<float, 2>{1.2f, 3.4f}) << '\n';
    std::cout << "Huge input: " << noise2D.noise(1e20f, 0.5f) << '\n';
    std::cout << "Infinite input: "
        << noise2D.noise(std::numeric_limits<float>::infinity(), 0.5f)
        << '\n';
}
#endif