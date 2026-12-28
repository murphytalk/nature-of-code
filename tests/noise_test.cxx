// Tests for the Perlin noise header: the documented [0, 1] range, the 0.5
// lattice/midpoint behavior, non-finite input handling, and API consistency.
#include <noise.hxx>

#include <array>
#include <cmath>
#include <limits>

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

namespace {
constexpr int kSamples = 1000;
}

TEST_CASE("noise stays in [0, 1]") {
    noise::PerlinNoise<1> n1(42);
    noise::PerlinNoise<2> n2(42);
    noise::PerlinNoise<3> n3(42);
    for (int i = 0; i < kSamples; ++i) {
        const float x = static_cast<float>(i) * 0.737f;
        CHECK(n1.noise(x) >= 0.0f);
        CHECK(n1.noise(x) <= 1.0f);
        CHECK(n2.noise(x, x * 0.5f) >= 0.0f);
        CHECK(n2.noise(x, x * 0.5f) <= 1.0f);
        CHECK(n3.noise(x, x * 0.5f, x * 0.25f) >= 0.0f);
        CHECK(n3.noise(x, x * 0.5f, x * 0.25f) <= 1.0f);
    }
}

TEST_CASE("0.5 at every integer lattice point") {
    noise::PerlinNoise<2> n2(7);
    for (int x = -3; x <= 3; ++x) {
        for (int y = -3; y <= 3; ++y) {
            CHECK(n2.noise(static_cast<float>(x), static_cast<float>(y)) ==
                  doctest::Approx(0.5f));
        }
    }
}

TEST_CASE("non-finite and huge input returns 0.5") {
    noise::PerlinNoise<2> n2(42);
    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(n2.noise(inf, 0.5f) == doctest::Approx(0.5f));
    CHECK(n2.noise(-inf, 0.5f) == doctest::Approx(0.5f));
    CHECK(n2.noise(nan, 0.5f) == doctest::Approx(0.5f));
    CHECK(n2.noise(1e20f, 0.5f) == doctest::Approx(0.5f));
}

TEST_CASE("negative coordinates wrap, not flip") {
    noise::PerlinNoise<2> n2(3);
    // -1 wraps to 255: the value at -0.5 must equal the value at 255.5.
    CHECK(n2.noise(-0.5f, 0.5f) == doctest::Approx(n2.noise(255.5f, 0.5f)));
}

TEST_CASE("array overload matches the variadic overload") {
    noise::PerlinNoise<2> n2(42);
    const std::array<float, 2> p{1.2f, 3.4f};
    CHECK(n2.noise(p) == doctest::Approx(n2.noise(1.2f, 3.4f)));
}

TEST_CASE("same seed reproduces, different seed differs") {
    noise::PerlinNoise<2> a(1), b(1), c(2);
    float diff = 0.0f;
    for (int i = 1; i < kSamples; ++i) {
        const float x = static_cast<float>(i) * 0.123f;
        CHECK(a.noise(x, x) == b.noise(x, x));
        diff += std::fabs(a.noise(x, x) - c.noise(x, x));
    }
    // Accumulated over many samples, a different permutation table must
    // diverge; a single-point comparison could fluke an equal value.
    CHECK(diff > 0.5f);
}

TEST_CASE("fbm stays in [0, 1] and accepts const noise") {
    const noise::PerlinNoise<2> n2(42);
    for (int i = 0; i < kSamples; ++i) {
        const float v = noise::fbm(n2, static_cast<float>(i) * 0.311f,
                                   static_cast<float>(i) * 0.127f);
        CHECK(v >= 0.0f);
        CHECK(v <= 1.0f);
    }
}
