// Algebra 모듈 단위 시험 (Mathoryta::Algebra 만 링크).
#include <doctest/doctest.h>

#include <cmath>
#include <limits>
#include <numeric>
#include <vector>

#include <mathoryta/algebra/Algebra.hpp>
#include <mathoryta/base/NumericTraits.hpp>

using namespace mathoryta;

namespace {
template <class T>
bool near(T a, T b, T tol) {
    return std::abs(a - b) <= tol * std::max(T(1), std::abs(b));
}
} // namespace

TEST_CASE("Polynomial: construction trims exact trailing zeros") {
    Polynomial<double> p{1.0, 2.0, 0.0, 0.0};
    CHECK(p.degree() == 1);
    CHECK(Polynomial<double>{}.degree() == -1);
    CHECK(Polynomial<double>{0.0}.isZero());
    CHECK(p.coefficient(5) == 0.0);
    CHECK(p.leading() == 2.0);
}

TEST_CASE("Polynomial: Horner evaluation and derivative") {
    Polynomial<double> p{-1.0, 0.0, 1.0}; // x² - 1
    CHECK(p(3.0) == 8.0);
    CHECK(p(1.0) == 0.0);
    auto [v, d] = p.evaluateWithDerivative(3.0);
    CHECK(v == 8.0);
    CHECK(d == 6.0);
    CHECK(p.derivative() == Polynomial<double>{0.0, 2.0});
    CHECK(Polynomial<double>{5.0}.derivative().isZero());
}

TEST_CASE("Polynomial: integral and definite integral") {
    Polynomial<double> p{0.0, 0.0, 3.0}; // 3x²
    CHECK(p.integral(1.0) == Polynomial<double>{1.0, 0.0, 0.0, 1.0});
    CHECK(p.definiteIntegral(0.0, 2.0) == doctest::Approx(8.0));
    CHECK(p.integral().derivative() == p);
}

TEST_CASE("Polynomial: arithmetic") {
    Polynomial<double> a{1.0, 1.0};  // x + 1
    Polynomial<double> b{-1.0, 1.0}; // x - 1
    CHECK(a * b == Polynomial<double>{-1.0, 0.0, 1.0});
    CHECK(a + b == Polynomial<double>{0.0, 2.0});
    CHECK((a - a).isZero());
    CHECK(a * 2.0 == Polynomial<double>{2.0, 2.0});
    CHECK((a * 0.0).isZero());
    CHECK(-a == Polynomial<double>{-1.0, -1.0});
    CHECK((a * Polynomial<double>{}).isZero());
}

TEST_CASE("Polynomial: fromRoots expands the product") {
    std::vector<double> roots{1.0, 2.0, 3.0};
    auto p = Polynomial<double>::fromRoots(roots);
    CHECK(p == Polynomial<double>{-6.0, 11.0, -6.0, 1.0});
    for (double r : roots) {
        CHECK(p(r) == 0.0);
    }
}

TEST_CASE("Polynomial: long division reconstructs the numerator") {
    Polynomial<double> num{-6.0, 11.0, -6.0, 1.0};
    Polynomial<double> den{-1.0, 1.0};
    auto qr = divide(num, den);
    REQUIRE(qr);
    CHECK(qr->quotient == Polynomial<double>{6.0, -5.0, 1.0});
    CHECK(qr->remainder.isZero());

    Polynomial<double> n2{1.0, 0.0, 1.0}; // x² + 1
    auto qr2 = divide(n2, den);
    REQUIRE(qr2);
    CHECK(qr2->remainder == Polynomial<double>{2.0});
    CHECK(qr2->quotient * den + qr2->remainder == n2);

    auto small = divide(den, n2);
    REQUIRE(small);
    CHECK(small->quotient.isZero());
    CHECK(small->remainder == den);

    auto bad = divide(n2, Polynomial<double>{});
    REQUIRE_FALSE(bad);
    CHECK(bad.error().code == MathErrorCode::DivisionByZero);
}

TEST_CASE("Polynomial: realRoots by degree") {
    CHECK(Polynomial<double>{}.realRoots().error().code == MathErrorCode::DomainError);
    CHECK(Polynomial<double>{3.0}.realRoots()->count == 0);
    auto r = Polynomial<double>{-6.0, 11.0, -6.0, 1.0}.realRoots();
    REQUIRE(r);
    REQUIRE(r->count == 3);
    CHECK(r->values[0] == doctest::Approx(1.0));
    CHECK(r->values[1] == doctest::Approx(2.0));
    CHECK(r->values[2] == doctest::Approx(3.0));
    CHECK(Polynomial<double>{1.0, 0.0, 0.0, 0.0, 1.0}.realRoots().error().code == MathErrorCode::Unsupported);
    CHECK(Polynomial<double>{2.0, 4.0}.trimmed(0.0).degree() == 1);
    CHECK(Polynomial<double>{2.0, 1e-20}.trimmed(1e-10).degree() == 0);
}

TEST_CASE("solveLinear: unique, none and infinite") {
    auto r = solveLinear(2.0, -4.0);
    REQUIRE(r);
    REQUIRE(r->count == 1);
    CHECK(r->values[0] == 2.0);
    CHECK(solveLinear(0.0, 1.0)->count == 0);
    CHECK(solveLinear(0.0, 0.0).error().code == MathErrorCode::DomainError);
    CHECK(solveLinear(std::numeric_limits<double>::quiet_NaN(), 1.0).error().code == MathErrorCode::NonFiniteInput);
}

TEST_CASE("solveQuadratic: two, one and no real roots") {
    auto r = solveQuadratic(1.0, -3.0, 2.0);
    REQUIRE(r);
    REQUIRE(r->count == 2);
    CHECK(r->values[0] == 1.0);
    CHECK(r->values[1] == 2.0);
    auto d = solveQuadratic(1.0, -2.0, 1.0);
    REQUIRE(d->count == 1);
    CHECK(d->values[0] == 1.0);
    CHECK(solveQuadratic(1.0, 0.0, 1.0)->count == 0);
    CHECK(solveQuadratic(0.0, 2.0, -4.0)->values[0] == 2.0); // 1 차로 떨어진다
}

TEST_CASE("solveQuadratic: stable formula keeps the small root accurate") {
    // x² - 1e8 x + 1 = 0: 작은 근 ≈ 1e-8. 교과서 공식은 상쇄로 큰 상대 오차.
    auto r = solveQuadratic(1.0, -1e8, 1.0);
    REQUIRE(r->count == 2);
    CHECK(near(r->values[0], 1e-8, 1e-15));
    CHECK(near(r->values[1], 1e8, 1e-15));
    // 거대 · 미소 계수도 크기 조정으로 넘치지 않는다
    auto big = solveQuadratic(1e300, -3e300, 2e300);
    REQUIRE(big->count == 2);
    CHECK(near(big->values[0], 1.0, 1e-15));
    auto tiny = solveQuadratic(1e-300, -3e-300, 2e-300);
    REQUIRE(tiny->count == 2);
    CHECK(near(tiny->values[1], 2.0, 1e-15));
}

TEST_CASE("solveQuadraticComplex: complex conjugate roots") {
    auto r = solveQuadraticComplex(1.0, 2.0, 5.0); // -1 ± 2i
    REQUIRE(r);
    CHECK((*r)[0].real() == doctest::Approx(-1.0));
    CHECK((*r)[0].imag() == doctest::Approx(-2.0));
    CHECK((*r)[1].imag() == doctest::Approx(2.0));
    auto real = solveQuadraticComplex(1.0, -3.0, 2.0);
    CHECK((*real)[0].real() == 1.0);
    CHECK((*real)[1].imag() == 0.0);
    CHECK(solveQuadraticComplex(0.0, 1.0, 1.0).error().code == MathErrorCode::InvalidArgument);
}

TEST_CASE("solveCubic: three, one, double and triple roots") {
    auto three = solveCubic(2.0, -12.0, 22.0, -12.0); // 2(x-1)(x-2)(x-3)
    REQUIRE(three->count == 3);
    CHECK(near(three->values[0], 1.0, 1e-14));
    CHECK(near(three->values[1], 2.0, 1e-14));
    CHECK(near(three->values[2], 3.0, 1e-14));

    auto one = solveCubic(1.0, 0.0, 1.0, -2.0); // (x-1)(x²+x+2)
    REQUIRE(one->count == 1);
    CHECK(near(one->values[0], 1.0, 1e-15));

    auto dbl = solveCubic(1.0, -4.0, 5.0, -2.0); // (x-1)²(x-2)
    REQUIRE(dbl->count == 2);
    CHECK(near(dbl->values[0], 1.0, 1e-7));
    CHECK(near(dbl->values[1], 2.0, 1e-12));

    auto triple = solveCubic(1.0, -3.0, 3.0, -1.0); // (x-1)³
    REQUIRE(triple->count >= 1);
    CHECK(near(triple->values[0], 1.0, 1e-5));

    auto zeroRoot = solveCubic(1.0, -1.0, 0.0, 0.0); // x²(x-1)
    REQUIRE(zeroRoot->count == 2);
    CHECK(zeroRoot->values[0] == 0.0);
    CHECK(zeroRoot->values[1] == 1.0);

    CHECK(solveCubic(0.0, 1.0, -3.0, 2.0)->count == 2); // 2 차로 떨어진다
}

TEST_CASE("solveCubic: float and long double instantiations") {
    auto f = solveCubic(1.0f, -6.0f, 11.0f, -6.0f);
    REQUIRE(f->count == 3);
    CHECK(near(f->values[2], 3.0f, 1e-5f));
    auto ld = solveCubic(1.0L, -6.0L, 11.0L, -6.0L);
    REQUIRE(ld->count == 3);
    CHECK(near(ld->values[0], 1.0L, 1e-15L));
}

TEST_CASE("Algebra: std::gcd and std::lcm are the integer tools") {
    CHECK(std::gcd(12, 18) == 6);
    CHECK(std::lcm(4, 6) == 12);
}
