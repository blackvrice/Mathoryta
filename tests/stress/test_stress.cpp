// 스트레스 · 경계 조건 시험: 극단적인 크기, 빈 입력, 퇴화 입력, NaN/Inf, 큰 데이터에서
// 충돌 · 무한 루프 · 조용한 오답 없이 문서화된 결과(값 또는 MathError)를 내는지 확인한다.
#include <doctest/doctest.h>

#include "TestRandom.hpp"

#include <mathoryta/Mathoryta.hpp>

#include <cmath>
#include <limits>
#include <vector>

using namespace mathoryta;
using test::Random;

namespace {
constexpr double kMax = std::numeric_limits<double>::max();
constexpr double kMinNormal = std::numeric_limits<double>::min();
constexpr double kDenorm = std::numeric_limits<double>::denorm_min();
const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();
} // namespace

TEST_CASE("Norms do not overflow or underflow at the extremes of the double range") {
    const FixedVector<double, 3> big{kMax / 2, kMax / 2, kMax / 2};
    CHECK(std::isinf(norm(big))); // 문서화: norm() 은 빠른 경로 — 넘칠 수 있다
    CHECK(stableNorm(big) == doctest::Approx(std::sqrt(3.0) * (kMax / 2)));
    const FixedVector<double, 2> tiny{kDenorm * 3, kDenorm * 4};
    CHECK(stableNorm(tiny) == kDenorm * 5);
    auto n = normalize(FixedVector<double, 3>{1e-300, 1e-300, 0.0});
    REQUIRE(n);
    CHECK((*n)[0] == doctest::Approx(std::sqrt(0.5)));

    // Σa² 는 넘치지만 결과 sqrt(4·(max/4)²) = max/2 는 표현 가능 — 크기 조정 제곱합이 넘침 없이 계산한다
    DynamicMatrix<double> m(2, 2, {kMax / 4, kMax / 4, kMax / 4, kMax / 4});
    CHECK(norm(m, MatrixNorm::Frobenius) == doctest::Approx(kMax / 2).epsilon(1e-15));
    DynamicMatrix<double> s(2, 2, {kMinNormal, 0, 0, kMinNormal});
    CHECK(norm(s, MatrixNorm::Frobenius) == doctest::Approx(std::sqrt(2.0) * kMinNormal));
}

TEST_CASE("Empty and zero-sized inputs") {
    const std::vector<double> empty;
    CHECK(mean(empty).error().code == MathErrorCode::EmptyInput);
    CHECK(variance(empty).error().code == MathErrorCode::EmptyInput);
    CHECK(median(empty).error().code == MathErrorCode::EmptyInput);
    CHECK(variance(std::vector<double>{1.0}).error().code == MathErrorCode::InsufficientData);

    DynamicMatrix<double> z(0, 0);
    auto d = determinant(z);
    REQUIRE(d);
    CHECK(*d == 1.0); // 빈 곱
    auto zz = multiply(DynamicMatrix<double>(3, 0), DynamicMatrix<double>(0, 4));
    REQUIRE(zz);
    CHECK(*zz == DynamicMatrix<double>(3, 4, 0.0));
    CHECK(rank(z) == 0u);
    CHECK(Polynomial<double>{}.degree() == -1);
    CHECK(Polynomial<double>{0.0, 0.0}.degree() == -1);
}

TEST_CASE("Non-finite inputs are reported, not silently propagated into decisions") {
    DynamicMatrix<double> a(2, 2, {1, kNaN, 3, 4});
    CHECK(inverse(a).error().code == MathErrorCode::NonFiniteInput);
    CHECK(solve(a, DynamicVector<double>{1, 2}).error().code == MathErrorCode::NonFiniteInput);
    DynamicMatrix<double> b(2, 2, {1, kInf, 3, 4});
    CHECK(inverse(b).error().code == MathErrorCode::NonFiniteInput);

    // 문서화된 정책: 산술 통계는 NaN 을 IEEE 규칙대로 전파, 순서 통계는 NonFiniteInput
    CHECK(std::isnan(*mean(std::vector<double>{1, kNaN})));
    CHECK(std::isinf(*mean(std::vector<double>{1, kInf})));
    CHECK(median(std::vector<double>{1, kNaN, 2}).error().code == MathErrorCode::NonFiniteInput);
    const auto cleaned = removeNonFinite(std::vector<double>{1, kNaN, 2, kInf, -kInf, 3});
    CHECK(cleaned == std::vector<double>{1, 2, 3});

    CHECK(solveQuadratic(kNaN, 1.0, 1.0).error().code == MathErrorCode::NonFiniteInput);
}

TEST_CASE("Singular and nearly singular systems") {
    DynamicMatrix<double> s(3, 3, {1, 2, 3, 4, 5, 6, 7, 8, 9});
    // 정확히 특이하지만 반올림 때문에 피벗이 정확한 0 이 아닐 수 있다 — 기본 정책(정확한 0 만 특이)과 허용치 정책 모두 확인
    auto plain = inverse(s);
    if (plain) {
        auto k = conditionNumber(s);
        REQUIRE(k);
        CHECK(*k > 1e15); // 역행렬이 나왔다면 조건수가 그 위험을 드러내야 한다
    } else {
        CHECK(plain.error().code == MathErrorCode::SingularMatrix);
    }
    EliminationOptions<double> tol{.pivotTolerance = 1e-12};
    CHECK(inverse(s, tol).error().code == MathErrorCode::SingularMatrix);
    CHECK(rank(s) == 2u);

    DynamicMatrix<double> zeros(4, 4, 0.0);
    CHECK(inverse(zeros).error().code == MathErrorCode::SingularMatrix);
    CHECK(*determinant(zeros) == 0.0);
    auto k = conditionNumber(zeros);
    REQUIRE(k);
    CHECK(std::isinf(*k));
}

TEST_CASE("Badly scaled matrices: partial pivoting handles rows spanning 1e-150 .. 1e150") {
    DynamicMatrix<double> a(3, 3, {1e-150, 1, 0, 1, 1e150, 1, 0, 1, 1e-150});
    auto x = solve(a, DynamicVector<double>{1, 1, 1});
    REQUIRE(x);
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(std::isfinite((*x)[i]));
    }
    auto ax = multiply(a, *x);
    REQUIRE(ax);
    // 큰 원소에 비례한 역방향 오차만 보장된다
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(std::abs((*ax)[i] - 1.0) <= 1e-10 * (1.0 + 1e150 * std::abs((*x)[1])));
    }
}

TEST_CASE("Polynomial and equation edge cases: degenerate leading terms and huge coefficients") {
    auto lin = solveQuadratic(0.0, 2.0, -4.0); // 1 차로 떨어짐
    REQUIRE(lin);
    REQUIRE(lin->count == 1);
    CHECK(lin->values[0] == 2.0);
    CHECK(solveQuadratic(0.0, 0.0, 1.0)->count == 0);
    // 계수가 1e200 규모: 판별식 b² 는 넘치지만 크기 조정으로 근을 구한다
    auto big = solveQuadratic(1e200, -3e200, 2e200);
    REQUIRE(big);
    REQUIRE(big->count == 2);
    CHECK(big->values[0] == doctest::Approx(1.0));
    CHECK(big->values[1] == doctest::Approx(2.0));
    // 1e-200 규모도 마찬가지 (언더플로)
    auto small = solveQuadratic(1e-200, -3e-200, 2e-200);
    REQUIRE(small);
    REQUIRE(small->count == 2);
    CHECK(small->values[1] == doctest::Approx(2.0));
    // 3 중근
    auto triple = solveCubic(1.0, -3.0, 3.0, -1.0);
    REQUIRE(triple);
    REQUIRE(triple->count >= 1);
    for (double r : triple->roots()) {
        CHECK(r == doctest::Approx(1.0).epsilon(1e-5)); // 3 중근의 조건수 ∝ ε^(-2/3): 근 오차 ~ ε^(1/3)
    }
}

TEST_CASE("Geometry degenerate inputs") {
    using P3 = Point3<double>;
    const Triangle<double, 3> flat{P3{0, 0, 0}, P3{1, 1, 1}, P3{2, 2, 2}}; // 일직선
    const auto cp = closestPoint(flat, P3{0, 1, 0});
    CHECK(std::isfinite(cp[0]));
    CHECK(barycentric(flat, P3{1, 1, 1}).error().code == MathErrorCode::DomainError);
    CHECK(area(flat) == 0.0);

    const std::vector<Point2<double>> line{{0, 0}, {1, 1}, {2, 2}};
    CHECK(polygonArea(std::span<const Point2<double>>(line)) == 0.0);
    CHECK(polygonCentroid(std::span<const Point2<double>>(line)).error().code == MathErrorCode::DomainError);
    CHECK(polygonArea(std::span<const Point2<double>>{}) == 0.0);
}

TEST_CASE("Large inputs: statistics on 2 million samples, 300x300 LU") {
    Random rng(0x5eed);
    std::vector<double> x(2'000'000);
    for (auto& v : x) {
        v = rng.unit();
    }
    auto m = mean(x);
    auto v = variance(x);
    REQUIRE(m);
    REQUIRE(v);
    // U(0,1): 평균 1/2, 분산 1/12. 표본 오차 표준편차 ≈ 0.29/sqrt(2e6) ≈ 2e-4 → 5σ = 1e-3
    CHECK(std::abs(*m - 0.5) < 1e-3);
    CHECK(std::abs(*v - 1.0 / 12.0) < 1e-3);
    RunningStatistics<double> rs;
    for (double s : x) {
        rs.add(s);
    }
    CHECK(rs.mean() == doctest::Approx(*m).epsilon(1e-13));
    CHECK(*rs.variance() == doctest::Approx(*v).epsilon(1e-11));

    const auto a = rng.wellConditioned(300);
    auto inv = inverse(a);
    REQUIRE(inv);
    auto prod = multiply(a, *inv);
    REQUIRE(prod);
    const auto r = *prod - DynamicMatrix<double>::identity(300);
    CHECK(norm(r, MatrixNorm::MaxAbs) < 1e-12);
}
