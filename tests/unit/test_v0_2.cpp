#include <doctest/doctest.h>

#include <mathoryta/algebra/Calculus.hpp>
#include <mathoryta/algebra/Interpolation.hpp>

#include <cmath>

using namespace mathoryta;

TEST_CASE("Mathoryta v0.2: Interpolation and Splines") {
    CHECK(lerp(10.0, 20.0, 0.25) == doctest::Approx(12.5));
    CHECK(inverseLerp(10.0, 20.0, 12.5) == doctest::Approx(0.25));
    CHECK(remap(0.0, 10.0, 100.0, 200.0, 5.0) == doctest::Approx(150.0));
    CHECK(smoothstep(0.0, 1.0, 0.5) == doctest::Approx(0.5));
    CHECK(smootherstep(0.0, 1.0, 0.5) == doctest::Approx(0.5));
    CHECK(cubicHermite(0.0, 0.0, 1.0, 0.0, 0.5) == doctest::Approx(0.5));
    CHECK(catmullRom(0.0, 1.0, 2.0, 3.0, 0.5) == doctest::Approx(1.5));
    CHECK(cubicBezier(0.0, 0.0, 1.0, 1.0, 0.5) == doctest::Approx(0.5));
}

TEST_CASE("Mathoryta v0.2: Numerical Calculus and Root Finding") {
    // d/dx (x^3) at x = 2 -> 12
    auto d = numericalDerivative([](double x) { return x * x * x; }, 2.0);
    REQUIRE(d.has_value());
    CHECK(*d == doctest::Approx(12.0).epsilon(1e-6));

    // integral_0^1 x^2 dx = 1/3
    auto trap = trapezoidIntegrate([](double x) { return x * x; }, 0.0, 1.0, 256);
    REQUIRE(trap.has_value());
    CHECK(*trap == doctest::Approx(1.0 / 3.0).epsilon(1e-4));

    auto simp = simpsonIntegrate([](double x) { return x * x * x; }, 0.0, 2.0, 64);
    REQUIRE(simp.has_value());
    CHECK(*simp == doctest::Approx(4.0).epsilon(1e-9));

    // root of x^2 - 2 = 0 in [1, 2] -> sqrt(2)
    auto root = bisectRoot([](double x) { return x * x - 2.0; }, 1.0, 2.0, 1e-10);
    REQUIRE(root.has_value());
    CHECK(*root == doctest::Approx(std::sqrt(2.0)).epsilon(1e-8));
}
