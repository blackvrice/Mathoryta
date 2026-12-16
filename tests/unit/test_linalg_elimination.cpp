// LinearAlgebra: 행렬식 · 역행렬 · 선형계 · 계수 · 조건수
#include <doctest/doctest.h>

#include <cmath>
#include <limits>

#include <mathoryta/linalg/LinearAlgebra.hpp>

using namespace mathoryta;
using DM = DynamicMatrix<double>;
using DV = DynamicVector<double>;

TEST_CASE("determinant: fixed closed forms and dynamic LU agree") {
    FixedMatrix<double, 2, 2> m2{1, 2, 3, 4};
    CHECK(determinant(m2) == -2.0);
    FixedMatrix<double, 3, 3> m3{2, -3, 1, 2, 0, -1, 1, 4, 5};
    CHECK(determinant(m3) == doctest::Approx(49.0));
    CHECK(*determinant(DM(3, 3, {2, -3, 1, 2, 0, -1, 1, 4, 5})) == doctest::Approx(49.0));
    FixedMatrix<double, 4, 4> m4{1, 0, 2, -1, 3, 0, 0, 5, 2, 1, 4, -3, 1, 0, 5, 0};
    CHECK(determinant(m4) == doctest::Approx(30.0));
    CHECK(*determinant(DM(4, 4, {1, 0, 2, -1, 3, 0, 0, 5, 2, 1, 4, -3, 1, 0, 5, 0})) == doctest::Approx(30.0));
    CHECK(determinant(FixedMatrix<double, 1, 1>{7}) == 7.0);
    CHECK(*determinant(DM()) == 1.0);
}

TEST_CASE("determinant: singular gives zero, permutation sign is tracked") {
    CHECK(*determinant(DM(3, 3, {1, 2, 3, 2, 4, 6, 1, 1, 1})) == 0.0);
    CHECK(determinant(FixedMatrix<double, 4, 4>{1, 2, 3, 4, 2, 4, 6, 8, 0, 1, 0, 1, 1, 0, 0, 1}) == 0.0);
    // 행 교환 한 번 → 부호 반전
    CHECK(*determinant(DM(2, 2, {0, 1, 1, 0})) == -1.0);
    CHECK(determinant(DM(2, 3)).error().code == MathErrorCode::DimensionMismatch);
    DM n(2, 2, {1, 2, 3, 4});
    n(0, 0) = std::numeric_limits<double>::quiet_NaN();
    CHECK(std::isnan(*determinant(n)));
}

TEST_CASE("inverse: A · A⁻¹ = I for fixed and dynamic") {
    FixedMatrix<double, 3, 3> a{4, 7, 2, 3, 6, 1, 2, 5, 3};
    auto inv = inverse(a);
    REQUIRE(inv);
    const auto id = a * *inv;
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            CHECK(id(i, j) == doctest::Approx(i == j ? 1.0 : 0.0).epsilon(1e-12));
        }
    }
    DM d(3, 3, {4, 7, 2, 3, 6, 1, 2, 5, 3});
    auto dinv = inverse(d);
    REQUIRE(dinv);
    for (std::size_t i = 0; i < 9; ++i) {
        CHECK(dinv->data()[i] == doctest::Approx(inv->elements[i]).epsilon(1e-14));
    }
}

TEST_CASE("inverse: errors for singular, non-square and non-finite input") {
    CHECK(inverse(DM(2, 2, {1, 2, 2, 4})).error().code == MathErrorCode::SingularMatrix);
    CHECK(inverse(FixedMatrix<double, 2, 2>{1, 2, 2, 4}).error().code == MathErrorCode::SingularMatrix);
    CHECK(inverse(DM(2, 3)).error().code == MathErrorCode::DimensionMismatch);
    DM inf(2, 2, {1, 0, 0, std::numeric_limits<double>::infinity()});
    CHECK(inverse(inf).error().code == MathErrorCode::NonFiniteInput);
    // 크기가 다른 행 — 전역 임계값이 아니라 정확한 0 피벗만 특이로 본다
    auto scaled = inverse(DM(2, 2, {1, 0, 0, 1e-20}));
    REQUIRE(scaled);
    CHECK((*scaled)(1, 1) == doctest::Approx(1e20));
    // 사용자 허용 오차
    CHECK(inverse(DM(2, 2, {1, 0, 0, 1e-20}), EliminationOptions<double>{1e-10}).error().code == MathErrorCode::SingularMatrix);
}

TEST_CASE("solve: vector and matrix right-hand sides") {
    DM a(3, 3, {2, 1, -1, -3, -1, 2, -2, 1, 2});
    DV b{8, -11, -3};
    auto x = solve(a, b);
    REQUIRE(x);
    CHECK((*x)[0] == doctest::Approx(2.0));
    CHECK((*x)[1] == doctest::Approx(3.0));
    CHECK((*x)[2] == doctest::Approx(-1.0));
    auto X = solve(a, DM(3, 2, {8, 1, -11, 0, -3, 0}));
    REQUIRE(X);
    CHECK((*X)(2, 0) == doctest::Approx(-1.0));
    const DM residual = a * *X - DM(3, 2, {8, 1, -11, 0, -3, 0});
    CHECK(norm(residual, MatrixNorm::MaxAbs) < 1e-14);

    auto fx = solve(FixedMatrix<double, 2, 2>{1, 1, 1, -1}, FixedVector<double, 2>{3, 1});
    REQUIRE(fx);
    CHECK(*fx == FixedVector<double, 2>{2, 1});
    CHECK(solve(a, DV{1, 2}).error().code == MathErrorCode::DimensionMismatch);
    CHECK(solve(DM(2, 2, {1, 2, 2, 4}), DV{1, 2}).error().code == MathErrorCode::SingularMatrix);
    CHECK(solve(a, DV{1, std::numeric_limits<double>::quiet_NaN(), 3}).error().code == MathErrorCode::NonFiniteInput);
}

TEST_CASE("rank: full, deficient, rectangular, zero") {
    CHECK(rank(DM::identity(4)) == 4);
    CHECK(rank(DM(3, 3, {1, 2, 3, 2, 4, 6, 1, 1, 1})) == 2);
    CHECK(rank(DM(2, 4, {1, 2, 3, 4, 2, 4, 6, 8})) == 1);
    CHECK(rank(DM(3, 3)) == 0);
    CHECK(rank(DM()) == 0);
    CHECK(rank(DM(2, 2, {1, 0, 0, 1e-20})) == 1);           // 수치적 계수 (자동 허용 오차)
    CHECK(rank(DM(2, 2, {1, 0, 0, 1e-20}), 0.0) == 2);      // 정확한 계수
}

TEST_CASE("conditionNumber: identity, scaled, singular, Hilbert") {
    CHECK(*conditionNumber(DM::identity(3)) == 1.0);
    CHECK(*conditionNumber(DM(2, 2, {1, 0, 0, 1e-6})) == doctest::Approx(1e6));
    CHECK(std::isinf(*conditionNumber(DM(2, 2, {1, 2, 2, 4}))));
    // 힐베르트 행렬 H5: κ₁ ≈ 9.437e5 (알려진 값 943656)
    DM h(5, 5);
    for (std::size_t i = 0; i < 5; ++i) {
        for (std::size_t j = 0; j < 5; ++j) {
            h(i, j) = 1.0 / static_cast<double>(i + j + 1);
        }
    }
    CHECK(*conditionNumber(h) == doctest::Approx(943656.0).epsilon(1e-6));
    CHECK(*conditionNumber(FixedMatrix<double, 2, 2>{2, 0, 0, 1}) == 2.0);
    CHECK(conditionNumber(DM(2, 3)).error().code == MathErrorCode::DimensionMismatch);
}

TEST_CASE("elimination: float and long double instantiations") {
    DynamicMatrix<float> f(2, 2, {4, 3, 6, 3});
    CHECK(*determinant(f) == doctest::Approx(-6.0f));
    REQUIRE(inverse(f));
    DynamicMatrix<long double> ld(2, 2, {4, 3, 6, 3});
    CHECK(static_cast<double>(*determinant(ld)) == doctest::Approx(-6.0));
    CHECK(rank(ld) == 2);
}
