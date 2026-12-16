// LinearAlgebra: FixedVector · FixedMatrix
#include <doctest/doctest.h>

#include <cmath>
#include <limits>
#include <numbers>

#include <mathoryta/linalg/LinearAlgebra.hpp>

using namespace mathoryta;
using V3 = FixedVector<double, 3>;
using M3 = FixedMatrix<double, 3, 3>;

TEST_CASE("FixedVector: constexpr arithmetic, dot and cross") {
    constexpr V3 a{1.0, 0.0, 0.0};
    constexpr V3 b{0.0, 1.0, 0.0};
    static_assert(cross(a, b) == V3{0.0, 0.0, 1.0});
    static_assert(dot(a, b) == 0.0);
    static_assert((a + b) * 2.0 == V3{2.0, 2.0, 0.0});
    static_assert(V3::unit(2) == V3{0.0, 0.0, 1.0});
    static_assert(sizeof(V3) == 3 * sizeof(double), "inline storage, no overhead");
    CHECK((a - b).y() == -1.0);
    CHECK(-a == V3{-1.0, 0.0, 0.0});
    CHECK(cross(FixedVector<double, 2>{1.0, 0.0}, FixedVector<double, 2>{0.0, 1.0}) == 1.0);
    CHECK(hadamard(V3{1, 2, 3}, V3{4, 5, 6}) == V3{4, 10, 18});
    CHECK(elementwiseDivide(V3{4, 10, 18}, V3{4, 5, 6}) == V3{1, 2, 3});
    CHECK(elementwiseMin(V3{1, 5, 3}, V3{4, 2, 6}) == V3{1, 2, 3});
    CHECK(elementwiseMax(V3{1, 5, 3}, V3{4, 2, 6}) == V3{4, 5, 6});
    CHECK(map(V3{1, 4, 9}, [](double x) { return std::sqrt(x); }) == V3{1, 2, 3});
}

TEST_CASE("FixedVector: integer element types") {
    using I3 = FixedVector<int, 3>;
    constexpr I3 a{1, 2, 3};
    static_assert(dot(a, a) == 14);
    static_assert(cross(a, I3{4, 5, 6}) == I3{-3, 6, -3});
    static_assert(a / 2 == I3{0, 1, 1});
}

TEST_CASE("FixedVector: norms, normalize, distance, lerp") {
    V3 v{3.0, 4.0, 0.0};
    CHECK(norm(v) == 5.0);
    CHECK(normSquared(v) == 25.0);
    CHECK(norm1(v) == 7.0);
    CHECK(normInf(v) == 4.0);
    CHECK(distance(v, V3{}) == 5.0);
    auto n = normalize(v);
    REQUIRE(n);
    CHECK(norm(*n) == doctest::Approx(1.0));
    CHECK(normalize(V3{}).error().code == MathErrorCode::DivisionByZero);
    CHECK(normalize(V3{std::numeric_limits<double>::quiet_NaN(), 0, 0}).error().code == MathErrorCode::NonFiniteInput);
    CHECK(lerp(V3{0, 0, 0}, V3{2, 4, 6}, 0.5) == V3{1, 2, 3});
}

TEST_CASE("FixedVector: stableNorm avoids overflow and underflow") {
    FixedVector<double, 2> big{1e200, 1e200};
    CHECK(std::isinf(norm(big)));
    CHECK(stableNorm(big) == doctest::Approx(std::sqrt(2.0) * 1e200));
    FixedVector<double, 2> small{3e-200, 4e-200};
    CHECK(norm(small) == 0.0);
    CHECK(stableNorm(small) == doctest::Approx(5e-200));
    auto nb = normalize(big);
    REQUIRE(nb);
    CHECK((*nb)[0] == doctest::Approx(1.0 / std::sqrt(2.0)));
}

TEST_CASE("FixedVector: projection, orthogonalization and robust angle") {
    V3 v{1.0, 1.0, 0.0};
    V3 x{2.0, 0.0, 0.0};
    CHECK(*project(v, x) == V3{1.0, 0.0, 0.0});
    CHECK(project(v, V3{}).error().code == MathErrorCode::DivisionByZero);
    CHECK(*orthogonalize(v, x) == V3{0.0, 1.0, 0.0});
    CHECK(*angle(x, v) == doctest::Approx(std::numbers::pi / 4));
    CHECK(*angle(x, -x) == doctest::Approx(std::numbers::pi));
    CHECK(*angle(x, x) == 0.0);
    // 아주 작은 각: acos(dot) 는 1 − cos 상쇄로 0 이 되지만 Kahan 식은 정확하다
    V3 tilted{1.0, 1e-9, 0.0};
    CHECK(*angle(x, tilted) == doctest::Approx(1e-9).epsilon(1e-6));
    CHECK(angle(x, V3{}).error().code == MathErrorCode::DivisionByZero);
}

TEST_CASE("FixedMatrix: row-major aggregate layout, identity, transpose") {
    constexpr FixedMatrix<double, 2, 3> m{1, 2, 3,
                                          4, 5, 6};
    static_assert(m(0, 2) == 3.0 && m(1, 0) == 4.0);
    static_assert(transpose(m)(2, 1) == 6.0);
    static_assert(M3::identity()(1, 1) == 1.0 && M3::identity()(0, 1) == 0.0);
    CHECK(m.row(1) == FixedVector<double, 3>{4, 5, 6});
    CHECK(m.col(1) == FixedVector<double, 2>{2, 5});
    CHECK(transpose(transpose(m)) == m);
    CHECK(trace(M3{1, 0, 0, 0, 2, 0, 0, 0, 3}) == 6.0);
    CHECK(M3::diagonal({1, 2, 3}) == M3{1, 0, 0, 0, 2, 0, 0, 0, 3});
    auto r = FixedMatrix<double, 2, 2>::fromRows({FixedVector<double, 2>{1, 2}, FixedVector<double, 2>{3, 4}});
    auto c = FixedMatrix<double, 2, 2>::fromColumns({FixedVector<double, 2>{1, 3}, FixedVector<double, 2>{2, 4}});
    CHECK(r == c);
    auto s = r;
    s.setRow(0, {9, 9});
    s.setCol(1, {7, 7});
    CHECK(s == FixedMatrix<double, 2, 2>{9, 7, 3, 7});
}

TEST_CASE("FixedMatrix: products and outer product") {
    constexpr FixedMatrix<double, 2, 3> a{1, 2, 3, 4, 5, 6};
    constexpr FixedMatrix<double, 3, 2> b{7, 8, 9, 10, 11, 12};
    constexpr auto c = a * b;
    static_assert(c == FixedMatrix<double, 2, 2>{58, 64, 139, 154});
    static_assert(a * FixedVector<double, 3>{1, 1, 1} == FixedVector<double, 2>{6, 15});
    CHECK(M3::identity() * M3{1, 2, 3, 4, 5, 6, 7, 8, 9} == M3{1, 2, 3, 4, 5, 6, 7, 8, 9});
    CHECK(outer(FixedVector<double, 2>{1, 2}, FixedVector<double, 3>{3, 4, 5}) == FixedMatrix<double, 2, 3>{3, 4, 5, 6, 8, 10});
    CHECK(hadamard(a, a) == FixedMatrix<double, 2, 3>{1, 4, 9, 16, 25, 36});
    CHECK((a + a) == a * 2.0);
    CHECK((a - a) == FixedMatrix<double, 2, 3>::zero());
    CHECK(-a == a * -1.0);
}

TEST_CASE("FixedMatrix: matrix norms") {
    FixedMatrix<double, 2, 2> m{1, -2, 3, 4};
    CHECK(norm(m, MatrixNorm::One) == 6.0);
    CHECK(norm(m, MatrixNorm::Infinity) == 7.0);
    CHECK(norm(m, MatrixNorm::MaxAbs) == 4.0);
    CHECK(norm(m, MatrixNorm::Frobenius) == doctest::Approx(std::sqrt(30.0)));
}
