// 회귀 시험: 결과가 버전 사이에 조용히 바뀌지 않도록 고정한다.
//  1) 정확히 표현 가능한 결과(정수 행렬식 · 정수 해 · 정확한 근 · 정수 데이터 통계)는 모든 빌드에서 값 그대로 비교.
//  2) 같은 빌드 안에서의 비트 단위 일관성: 연속/보폭(strided) 뷰, 반복 실행, 블록/비블록 경로.
//  3) 결정론 빌드(MATHORYTA_DETERMINISTIC_BUILD=1, FMA 축약 없음)에서는 결과 비트 패턴의 FNV-1a 해시를 고정한다.
//     초월 함수(sin, exp …)는 플랫폼 libm 마다 다르므로 해시 대상 계산에 쓰지 않는다 (+ − × ÷ √ 만 — IEEE 754 가 정확한 반올림을 보장).
//     해시가 바뀌면: 의도한 알고리즘 변경인지 확인하고, 그렇다면 CHANGELOG 에 적은 뒤 새 값으로 갱신한다.
#include <doctest/doctest.h>

#include "TestRandom.hpp"

#include <mathoryta/Mathoryta.hpp>

#include <bit>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace mathoryta;
using test::Random;

namespace {

class Fnv1a {
public:
    void add(double v) noexcept {
        const auto bits = std::bit_cast<std::uint64_t>(v == 0.0 ? 0.0 : v); // -0 과 +0 을 같게
        for (int i = 0; i < 8; ++i) {
            m_hash ^= (bits >> (8 * i)) & 0xffu;
            m_hash *= 0x100000001b3ull;
        }
    }
    void add(const DynamicMatrix<double>& m) noexcept {
        for (std::size_t i = 0; i < m.rows(); ++i) {
            for (std::size_t j = 0; j < m.cols(); ++j) {
                add(m(i, j));
            }
        }
    }
    void add(const DynamicVector<double>& v) noexcept {
        for (std::size_t i = 0; i < v.size(); ++i) {
            add(v[i]);
        }
    }
    [[nodiscard]] std::uint64_t value() const noexcept { return m_hash; }

private:
    std::uint64_t m_hash = 0xcbf29ce484222325ull;
};

void checkFrozen(const char* name, std::uint64_t actual, [[maybe_unused]] std::uint64_t frozen) {
    std::printf("[regression] %-22s 0x%016llx\n", name, static_cast<unsigned long long>(actual));
#if MATHORYTA_DETERMINISTIC_BUILD
    CHECK_MESSAGE(actual == frozen, name);
#endif
}

} // namespace

TEST_CASE("Frozen exact results (all builds)") {
    // 정수 행렬: 행렬식은 정수 -306. LU 는 나눗셈을 거치므로 상대 1e-15 로, 3x3 닫힌 식은 정수 연산만이라 정확히 비교
    const DynamicMatrix<double> a(3, 3, {6, 1, 1, 4, -2, 5, 2, 8, 7});
    CHECK(*determinant(a) == doctest::Approx(-306.0).epsilon(1e-15));
    const FixedMatrix<double, 3, 3> af{{6, 1, 1, 4, -2, 5, 2, 8, 7}};
    CHECK(determinant(af) == -306.0); // 3x3 닫힌 식은 정수 연산만 — 정확

    // 2의 거듭제곱 대각 + 순열: 해가 정확
    const DynamicMatrix<double> p(3, 3, {0, 4, 0, 0, 0, 0.5, 2, 0, 0});
    auto x = solve(p, DynamicVector<double>{8, 1, 6});
    REQUIRE(x);
    CHECK(*x == DynamicVector<double>{3, 2, 2});
    CHECK(rank(DynamicMatrix<double>(3, 3, {1, 2, 3, 2, 4, 6, 1, 0, 1})) == 2u);

    // 정확한 근
    auto q = solveQuadratic(1.0, -5.0, 6.0);
    REQUIRE(q);
    REQUIRE(q->count == 2);
    CHECK(q->values[0] == 2.0);
    CHECK(q->values[1] == 3.0);
    auto c = solveCubic(1.0, -6.0, 11.0, -6.0);
    REQUIRE(c);
    REQUIRE(c->count == 3);
    CHECK(c->values[0] == doctest::Approx(1.0).epsilon(1e-15));
    CHECK(c->values[1] == doctest::Approx(2.0).epsilon(1e-15));
    CHECK(c->values[2] == doctest::Approx(3.0).epsilon(1e-15));

    // 정수 데이터 통계 — 결과가 정확히 표현됨
    const std::vector<double> d{2, 4, 4, 4, 5, 5, 7, 9};
    CHECK(*mean(d) == 5.0);
    CHECK(*variance(d, VarianceKind::Population) == 4.0);
    CHECK(*standardDeviation(d, VarianceKind::Population) == 2.0);
    CHECK(*median(d) == 4.5);
    CHECK(*quantile(d, 0.25) == 4.0);
}

TEST_CASE("Bitwise consistency: contiguous vs strided views give identical results") {
    Random rng(0xb17);
    const std::size_t m = 37, k = 150, n = 29; // k > 128: 블록 경로
    const auto a = rng.matrix(m, k);
    const auto b = rng.matrix(k, n);
    auto cContig = multiply(a, b);
    REQUIRE(cContig);

    // 같은 데이터를 열 우선 버퍼에 담아 보폭이 다른 뷰로 곱한다 (비연속 경로)
    std::vector<double> aCol(m * k), bCol(k * n);
    auto aView = MatrixView<double>::columnMajor(aCol.data(), m, k);
    auto bView = MatrixView<double>::columnMajor(bCol.data(), k, n);
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = 0; j < k; ++j) {
            aView(i, j) = a(i, j);
        }
    }
    for (std::size_t i = 0; i < k; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            bView(i, j) = b(i, j);
        }
    }
    DynamicMatrix<double> cStrided(m, n);
    REQUIRE(multiplyInto(MatrixView<const double>(aView), MatrixView<const double>(bView), cStrided.view()));
    CHECK(cStrided == *cContig);

    // 반복 실행은 같은 비트를 낸다
    auto again = multiply(a, b);
    REQUIRE(again);
    CHECK(*again == *cContig);

    // 보폭이 있는 벡터 뷰의 내적도 연속 버퍼와 같은 비트를 낸다
    const auto v = rng.vector(1001, -3.0, 3.0);
    const auto w = rng.vector(1001, -3.0, 3.0);
    std::vector<double> interleaved(2 * v.size());
    for (std::size_t i = 0; i < v.size(); ++i) {
        interleaved[2 * i] = v[i];
        interleaved[2 * i + 1] = w[i];
    }
    const VectorView<const double> vs(interleaved.data(), v.size(), 2);
    const VectorView<const double> ws(interleaved.data() + 1, w.size(), 2);
    for (auto policy : {PrecisionPolicy::Fast, PrecisionPolicy::Balanced, PrecisionPolicy::Accurate}) {
        auto contiguous = dot(VectorView<const double>(std::span<const double>(v)), VectorView<const double>(std::span<const double>(w)), policy);
        auto strided = dot(vs, ws, policy);
        REQUIRE(contiguous);
        REQUIRE(strided);
        CHECK(*strided == *contiguous);
    }
}

TEST_CASE("Frozen bit patterns (deterministic builds)") {
    Random rng(0xf0f0);
    {
        Fnv1a h;
        auto c = multiply(rng.matrix(33, 200), rng.matrix(200, 17));
        REQUIRE(c);
        h.add(*c);
        checkFrozen("gemm 33x200x17", h.value(), 0xd7b5b82b33d23232ull);
    }
    {
        Fnv1a h;
        const auto a = rng.matrix(24, 24);
        auto inv = inverse(a);
        REQUIRE(inv);
        h.add(*inv);
        h.add(*determinant(a));
        auto x = solve(a, DynamicVector<double>(24, 1.0));
        REQUIRE(x);
        h.add(*x);
        checkFrozen("lu inverse/det/solve", h.value(), 0x141836a81651f44eull);
    }
    {
        Fnv1a h;
        const auto v = rng.vector(5000, -10.0, 10.0);
        const auto w = rng.vector(5000, 0.0, 1.0);
        for (auto policy : {PrecisionPolicy::Fast, PrecisionPolicy::Balanced, PrecisionPolicy::Accurate}) {
            h.add(*mean(v, policy));
            h.add(*variance(v, VarianceKind::Sample, policy));
        }
        h.add(*weightedMean(v, w));
        h.add(*standardDeviation(v));
        h.add(*covariance(v, w));
        h.add(*pearson(v, w));
        h.add(*median(v));
        h.add(*quantile(v, 0.9));
        auto fit = linearRegression(v, w);
        REQUIRE(fit);
        h.add(fit->slope);
        h.add(fit->intercept);
        checkFrozen("statistics", h.value(), 0x9e508b72a0a99391ull);
    }
    {
        Fnv1a h;
        Polynomial<double> p{1.5, -2.0, 0.25, 1.0};
        for (int i = -20; i <= 20; ++i) {
            h.add(p(0.37 * i));
        }
        // 3 차 근은 cbrt · acos 를 쓰므로 해시에서 뺀다 (2 차 해법은 √ 와 2 의 거듭제곱 크기 조정만 쓴다)
        auto qd = solveQuadratic(1e-3, 7.0, -2.5);
        REQUIRE(qd);
        for (double x : qd->roots()) {
            h.add(x);
        }
        checkFrozen("algebra", h.value(), 0xdebcec69c0684cbcull);
    }
}
