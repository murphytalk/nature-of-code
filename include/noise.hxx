#pragma once

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <concepts> // C++20: concepts constrain the variadic overload.
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <random>
#include <type_traits>

// Dimensions is a compile-time parameter, so the compiler knows the
// coordinate array size and unrolls evaluation for each
// PerlinNoise<Dimensions> type.
template <std::size_t Dimensions> class PerlinNoise {
  static_assert(Dimensions >= 1 && Dimensions <= 8,
                "Dimensions must be between 1 and 8");

public:
  explicit PerlinNoise(std::uint32_t seed = 0) {
    // Justification (points 1 & 4):
    // Double the permutation table to 512 uint8_t entries (512 bytes total vs
    // 1024 bytes for int[256]). This cuts per-element cache footprint by 4x and
    // removes the `& 255` bitmask from every hash lookup in the inner loop.
    std::iota(permutation_.begin(), permutation_.begin() + 256,
              std::uint8_t{0});

    std::mt19937 generator(seed);
    std::shuffle(permutation_.begin(), permutation_.begin() + 256, generator);
    std::copy_n(permutation_.begin(), 256, permutation_.begin() + 256);
  }

  // Justification:
  // - Point 1 (integer wrap + doubled table): Replace expensive std::fmod with
  //   floor + int64_t cast + `& 255` (valid for negative coordinates on two's
  //   complement when coordinates fit in int64_t). Combined with the 512-entry
  //   permutation table, inner lookups no longer need `& 255`.
  // - Point 2 (debug-only finiteness check): Gate std::isfinite behind assert()
  //   to eliminate branching and throw-path codegen overhead in release builds
  //   (-DNDEBUG) while still catching NaN/Inf during debugging.
  // - Point 3 (conditional std::lerp): Guarded behind `#ifdef USE_LERP`;
  //   otherwise uses `v0 + w * (v1 - v0)` so the compiler can emit a single FMA
  //   without std::lerp's extra NaN/Inf/endpoint handling.
  // - Point 4 (uint8_t permutation): Uses std::array<std::uint8_t, 512> to cut
  //   per-entry memory by 4x and improve cache locality.
  // - Point 5 (compile-time recursive evaluation): evalDimension<Dim>() reuses
  //   parent hashes across sibling corners, cutting permutation lookups from
  //   D * 2^D to 2^(D+1) - 2, removing the values[2^D] stack array, and
  //   unrolling completely at compile time for 1D/2D/3D (and up to 8D).
  // - Point 6 (float precision): Use float instead of double to halve memory
  //   bandwidth and enable higher SIMD throughput for procedural/graphics use.
  float noise(const std::array<float, Dimensions> &point) const {
    std::array<int, Dimensions> cell{};
    std::array<float, Dimensions> fraction{};
    std::array<float, Dimensions> weights{};

    for (std::size_t d = 0; d < Dimensions; ++d) {
      assert(std::isfinite(point[d]));

      const float floored = std::floor(point[d]);
      const auto base = static_cast<std::int64_t>(floored);

      cell[d] = static_cast<int>(base & 255);
      fraction[d] = point[d] - floored;
      weights[d] = fade(fraction[d]);
    }

    return evalDimension<0>(0, 0, cell, fraction, weights);
  }

  // C++20 constrained variadic overload:
  // - requires exactly Dimensions arguments;
  // - requires every argument to be convertible to float (point 6).
  template <typename... Args>
    requires(sizeof...(Args) == Dimensions &&
             (std::convertible_to<Args, float> && ...))
  float noise(Args... coordinates) const {
    // Pack the arguments into the array-based interface.
    return noise(
        std::array<float, Dimensions>{static_cast<float>(coordinates)...});
  }

private:
  // Stores values 0..255 duplicated into [256..511] as uint8_t so lookups at
  // hash + cell[d] + {0, 1} never overflow and fit in 512 bytes.
  std::array<std::uint8_t, 512> permutation_{};

  // Recursively evaluates the lattice hash tree from dimension 0 to
  // Dimensions - 1. Each internal node performs only 2 permutation lookups
  // instead of recomputing the full hash chain per corner, and no corner value
  // array is allocated. Interpolation uses std::lerp when USE_LERP is defined
  // and `v0 + w * (v1 - v0)` otherwise (point 3).
  template <std::size_t Dim>
  float evalDimension(int hash, std::size_t cornerBits,
                      const std::array<int, Dimensions> &cell,
                      const std::array<float, Dimensions> &fraction,
                      const std::array<float, Dimensions> &weights) const {
    if constexpr (Dim == Dimensions) {
      const std::size_t axis = static_cast<std::size_t>(hash) % Dimensions;
      const float sign = (hash & 128) ? -1.0f : 1.0f;
      const float offset = static_cast<float>((cornerBits >> axis) & 1);
      return sign * (fraction[axis] - offset);
    } else {
      const int baseIndex = hash + cell[Dim];
      const int hash0 = permutation_[static_cast<std::size_t>(baseIndex)];
      const int hash1 = permutation_[static_cast<std::size_t>(baseIndex + 1)];

      const float v0 =
          evalDimension<Dim + 1>(hash0, cornerBits, cell, fraction, weights);
      const float v1 = evalDimension<Dim + 1>(
          hash1, cornerBits | (std::size_t{1} << Dim), cell, fraction, weights);

#ifdef USE_LERP
      return std::lerp(v0, v1, weights[Dim]);
#else
      return v0 + weights[Dim] * (v1 - v0);
#endif
    }
  }

  // Quintic fade curve using float constants to match the float pipeline.
  static constexpr float fade(float t) {
    return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
  }
};

#ifdef TEST_MAIN
int main() {
  // The seed initializes the permutation. Use the same seed for repeatable
  // results within the same implementation and environment.
  PerlinNoise<2> noise2D(42);
  PerlinNoise<3> noise3D(42);

  // Variadic calls: argument count must match the template dimension.
  const float sample2D = noise2D.noise(1.2f, 3.4f);
  const float sample3D = noise3D.noise(1.2f, 3.4f, 5.6f);

  // The array-based overload is also available.
  const float arraySample = noise2D.noise(std::array<float, 2>{1.2f, 3.4f});

  std::cout << "2D sample: " << sample2D << '\n';
  std::cout << "3D sample: " << sample3D << '\n';
  std::cout << "2D array sample: " << arraySample << '\n';

  // This intentionally fails to compile: PerlinNoise<2> requires two
  // coordinates. const float invalid = noise2D.noise(1.0f, 2.0f, 3.0f);
}
#endif
