// 정확도 시험: 무작위(결정론) 입력에 대해 이론적 오차 한계 안에 드는지 확인한다.
// 허용 오차는 모두 알고리즘의 표준 오차 한계(Higham, "Accuracy and Stability of Numerical Algorithms")에서
// 유도한 식으로 정한다 — 측정 결과에 맞춰 넓힌 값이 아니다. 각 식은 시험 옆 주석에 적는다.
#include <doctest/doctest.h>

#include "TestRandom.hpp"

#include <mathoryta/Mathoryta.hpp>

#include <cmath>
#include <cstdint>
#include <utility>
#include <limits>
#include <numbers>
#include <vector>

using namespace mathoryta;
using test::Random;

namespace {

constexpr double kEps = std::numeric_limits<double>::epsilon();

using LMat = std::vector<long double>;

// long double 기준 행렬 곱과 |A||B|
void referenceProduct(const DynamicMatrix<double>& a, const DynamicMatrix<double>& b, LMat& c, LMat& absC) {
    const std::size_t m = a.rows(), k = a.cols(), n = b.cols();
    c.assign(m * n, 0.0L);
    absC.assign(m * n, 0.0L);
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t p = 0; p < k; ++p) {
            const long double aip = static_cast<long double>(a(i, p));
            for (std::size_t j = 0; j < n; ++j) {
                c[i * n + j] += aip * static_cast<long double>(b(p, j));
                absC[i * n + j] += std::abs(aip) * std::abs(static_cast<long double>(b(p, j)));
            }
        }
    }
}

double normInf(const DynamicVector<double>& v) {
    double r = 0.0;
    for (std::size_t i = 0; i < v.size(); ++i) {
        r = std::max(r, std::abs(v[i]));
    }
    return r;
}

DynamicMatrix<double> hilbert(std::size_t n) {
    DynamicMatrix<double> h(n, n);
    for (std::size_t i = 0; i < n; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            h(i, j) = 1.0 / static_cast<double>(i + j + 1);
        }
    }
    return h;
}

long double binom(int n, int k) {
    long double r = 1.0L;
    for (int i = 1; i <= k; ++i) {
        r = r * static_cast<long double>(n - k + i) / static_cast<long double>(i);
    }
    return r;
}

// Hilbert 역행렬의 닫힌 식 (모든 원소가 정수): (-1)^(i+j) (i+j-1) C(n+i-1, n-j) C(n+j-1, n-i) C(i+j-2, i-1)^2
long double hilbertInverse(int n, int i, int j) { // 1-기반
    const long double s = ((i + j) % 2 == 0) ? 1.0L : -1.0L;
    const long double c = binom(i + j - 2, i - 1);
    return s * static_cast<long double>(i + j - 1) * binom(n + i - 1, n - j) * binom(n + j - 1, n - i) * c * c;
}

} // namespace

TEST_CASE("gemm: componentwise error bound |C - Ĉ| <= γ_k |A||B| over blocked and unblocked sizes") {
    // 행렬 곱의 표준 한계: |C - fl(AB)| <= γ_k |A||B|, γ_k = kε/(1-kε).
    // 블록 크기(128 · 256)를 넘는 크기를 포함해 블록 경로를 모두 지난다.
    Random rng(0x6d617468ull);
    const std::size_t sizes[][3] = {{1, 1, 1}, {3, 5, 7}, {17, 33, 9}, {64, 64, 64}, {130, 70, 260}, {40, 300, 50}};
    for (const auto& s : sizes) {
        const auto a = rng.matrix(s[0], s[1]);
        const auto b = rng.matrix(s[1], s[2]);
        auto c = multiply(a, b);
        REQUIRE(c);
        LMat ref, absRef;
        referenceProduct(a, b, ref, absRef);
        const double k = static_cast<double>(s[1]);
        const long double gamma = static_cast<long double>((k * kEps) / (1.0 - k * kEps));
        for (std::size_t i = 0; i < s[0]; ++i) {
            for (std::size_t j = 0; j < s[2]; ++j) {
                const long double err = std::abs(static_cast<long double>((*c)(i, j)) - ref[i * s[2] + j]);
                REQUIRE(err <= gamma * absRef[i * s[2] + j]);
            }
        }
    }
}

TEST_CASE("Matrix identities: I·A = A exactly, (Aᵀ)ᵀ = A exactly, (AB)ᵀ = BᵀAᵀ bitwise") {
    Random rng(11);
    const auto a = rng.matrix(23, 31);
    const auto b = rng.matrix(31, 19);
    auto ia = multiply(DynamicMatrix<double>::identity(23), a);
    REQUIRE(ia);
    CHECK(*ia == a); // 1·x + 0·y 는 정확
    CHECK(transpose(transpose(a)) == a);
    // 같은 내적을 같은 k 순서로 계산하므로 비트 단위로 같아야 한다
    auto ab = multiply(a, b);
    auto btat = multiply(transpose(b), transpose(a));
    REQUIRE(ab);
    REQUIRE(btat);
    CHECK(transpose(*ab) == *btat);
}

TEST_CASE("solve: normwise backward error of LU with partial pivoting is O(n ε)") {
    // 역방향 오차 η = ||b - Ax||∞ / (||A||∞ ||x||∞ + ||b||∞). 부분 피벗 LU 는 η <= c·n·ε·ρ (ρ: 성장 인자).
    // 무작위 행렬에서 ρ 는 작다(실용적으로 n^(2/3) 이하). 여기서는 η <= 4 n ε 를 요구한다.
    Random rng(0x501fe);
    for (std::size_t n : {2u, 5u, 16u, 50u, 120u}) {
        for (int trial = 0; trial < 3; ++trial) {
            const auto a = rng.matrix(n, n); // 대각 지배가 아닌 일반 무작위 행렬
            DynamicVector<double> b(n);
            for (std::size_t i = 0; i < n; ++i) {
                b[i] = rng.uniform(-1.0, 1.0);
            }
            auto x = solve(a, b);
            REQUIRE(x);
            auto ax = multiply(a, *x);
            REQUIRE(ax);
            const auto r = b - *ax;
            const double eta = normInf(r) / (norm(a, MatrixNorm::Infinity) * normInf(*x) + normInf(b));
            CHECK(eta <= 4.0 * static_cast<double>(n) * kEps);
        }
    }
}

TEST_CASE("inverse: residual ||AX - I||₁ / (||A||₁ ||X||₁) is O(n ε)") {
    Random rng(0x1a7e);
    for (std::size_t n : {3u, 10u, 40u, 100u}) {
        const auto a = rng.matrix(n, n);
        auto x = inverse(a);
        REQUIRE(x);
        auto ax = multiply(a, *x);
        REQUIRE(ax);
        const auto residual = *ax - DynamicMatrix<double>::identity(n);
        const double rel = norm(residual, MatrixNorm::One) / (norm(a, MatrixNorm::One) * norm(*x, MatrixNorm::One));
        CHECK(rel <= 4.0 * static_cast<double>(n) * kEps);
    }
}

TEST_CASE("determinant: multiplicativity det(AB) = det(A)det(B) and triangular products") {
    // det 은 LU 피벗의 곱 — 상대 오차 한계 ≈ γ_n · κ 정도. 대각 지배 행렬(κ 작음)에서 1e3·n·ε 를 요구한다.
    Random rng(0xde7);
    for (std::size_t n : {2u, 4u, 8u, 20u}) {
        const auto a = rng.wellConditioned(n);
        const auto b = rng.wellConditioned(n);
        auto ab = multiply(a, b);
        REQUIRE(ab);
        const double da = *determinant(a), db = *determinant(b), dab = *determinant(*ab);
        CHECK(std::abs(dab - da * db) <= 1e3 * static_cast<double>(n) * kEps * std::abs(da * db));
    }
    // 상삼각 행렬: LU 가 행 교환 없이 대각을 그대로 쓰므로 det = Π diag (곱셈 n-1 번 → γ_{n-1})
    auto u = rng.matrix(12, 12);
    long double prod = 1.0L;
    for (std::size_t i = 0; i < 12; ++i) {
        for (std::size_t j = 0; j < i; ++j) {
            u(i, j) = 0.0;
        }
        u(i, i) = rng.uniform(1.0, 2.0);
        prod *= static_cast<long double>(u(i, i));
    }
    CHECK(std::abs(static_cast<long double>(*determinant(u)) - prod) <= 12.0L * static_cast<long double>(kEps) * std::abs(prod));
}

TEST_CASE("Hilbert matrices: inverse error tracks κ(H)·ε (ill-conditioned)") {
    // 전방 오차 한계: ||X - H⁻¹|| / ||H⁻¹|| <= c·n·ε·κ(H) (역방향 안정 알고리즘 + 조건수).
    // κ₁(H) 는 닫힌 식 역행렬로 정확히 계산한다. c = 4.
    for (int n : {4, 6, 8, 10}) {
        const auto h = hilbert(static_cast<std::size_t>(n));
        auto x = inverse(h);
        REQUIRE(x);
        long double exactNorm = 0.0L, errNorm = 0.0L;
        for (int j = 1; j <= n; ++j) { // 1-노름 = 열 절댓값 합의 최댓값
            long double colExact = 0.0L, colErr = 0.0L;
            for (int i = 1; i <= n; ++i) {
                const long double e = hilbertInverse(n, i, j);
                colExact += std::abs(e);
                colErr += std::abs(static_cast<long double>((*x)(static_cast<std::size_t>(i - 1), static_cast<std::size_t>(j - 1))) - e);
            }
            exactNorm = std::max(exactNorm, colExact);
            errNorm = std::max(errNorm, colErr);
        }
        const long double kappa = static_cast<long double>(norm(h, MatrixNorm::One)) * exactNorm;
        CHECK(errNorm / exactNorm <= 4.0L * n * static_cast<long double>(kEps) * kappa);
        // 조건수 추정치도 정확한 κ 와 같은 자릿수여야 한다 (역행렬 자체가 κε 만큼 틀리므로)
        auto kest = conditionNumber(h);
        REQUIRE(kest);
        CHECK(std::abs(static_cast<long double>(*kest) - kappa) <= 4.0L * n * static_cast<long double>(kEps) * kappa * kappa);
    }
}

TEST_CASE("Polynomial roots: backward error of recovered roots is O(ε)") {
    // 근 r 의 역방향 오차: |p(r)| / Σ|cᵢ||r|ⁱ. 안정적인 2·3 차 해법 + Newton 다듬기는 이것이 수 ε 이내다.
    // 근을 0.5 이상 떨어뜨려 생성하므로(잘 분리) 근 개수도 정확해야 한다.
    Random rng(0x9017);
    for (int trial = 0; trial < 200; ++trial) {
        const std::size_t degree = 2 + rng.below(2);
        std::vector<double> roots;
        while (roots.size() < degree) {
            const double r = rng.uniform(-10.0, 10.0);
            bool ok = true;
            for (double q : roots) {
                ok = ok && std::abs(q - r) >= 0.5;
            }
            if (ok) {
                roots.push_back(r);
            }
        }
        const double lead = rng.uniform(0.5, 4.0) * (rng.below(2) ? 1.0 : -1.0);
        auto p = Polynomial<double>::fromRoots(roots) * lead;
        auto found = p.realRoots();
        REQUIRE(found);
        REQUIRE(found->count == degree);
        for (double r : found->roots()) {
            double scale = 0.0, power = 1.0;
            for (double c : p.coefficients()) {
                scale += std::abs(c) * power;
                power *= std::abs(r);
            }
            CHECK(std::abs(p(r)) <= 8.0 * kEps * scale);
        }
    }
}

TEST_CASE("Statistics: mean and variance of shifted data against an exact reference") {
    // 데이터를 정확한 2진 격자에 둔다: xᵢ = 1e6 + kᵢ·2⁻¹⁶, kᵢ ∈ [0, 2¹⁶). 1e6 < 2²⁰ 이라 모든 xᵢ 가 double 로 정확하고,
    // 평균 · 분산은 정수 합 Σk, Σk² 에서 정확히 나온다 (long double 이 double 인 MSVC 에서도 기준값이 정확하다).
    // 교과서식 Σx² − n·x̄² 는 이 데이터에서 유효숫자를 거의 다 잃는다.
    Random rng(0x57a7);
    constexpr std::size_t n = 10000;
    std::vector<double> x(n);
    std::int64_t sk = 0, sk2 = 0;
    for (auto& v : x) {
        const std::int64_t k = rng.below(1u << 16);
        sk += k;
        sk2 += k * k;
        v = 1e6 + static_cast<double>(k) * 0x1.0p-16;
    }
    const auto ni = static_cast<std::int64_t>(n);
    const double exactMean = 1e6 + (static_cast<double>(sk) / static_cast<double>(n)) * 0x1.0p-16; // 반올림 2 번 (≤ 1 ulp)
    const double exactVar = static_cast<double>(ni * sk2 - sk * sk) / static_cast<double>(ni * (ni - 1)) * 0x1.0p-32;
    const double nd = static_cast<double>(n);
    // 조건수 κ = sqrt(1 + x̄²/s²) (Chan · Golub · LeVeque 1983)
    const double kappa = std::sqrt(1.0 + exactMean * exactMean / exactVar);

    // 평균 (모든 값이 양수라 Σ|x| = |Σx|): 쌍별 합 ≤ (128 + log₂n)ε, 보상 합 ≤ 2ε + nε², 나눗셈 · 기준값 반올림에 2ε 를 더한다
    const double pairBound = (128.0 + std::log2(nd) + 2.0) * kEps * exactMean;
    const double accBound = (4.0 + nd * kEps) * kEps * exactMean;
    CHECK(std::abs(*mean(x, PrecisionPolicy::Balanced) - exactMean) <= pairBound);
    CHECK(std::abs(*mean(x, PrecisionPolicy::Accurate) - exactMean) <= accBound);

    // 보정 2-패스 분산: 상대 오차 ≤ c·(nε + n²ε²κ²). 합 정책의 오차 상수를 c 로: Balanced 는 (128 + log₂n), Accurate 는 4.
    for (auto [policy, c] : {std::pair{PrecisionPolicy::Balanced, 128.0 + std::log2(nd)}, std::pair{PrecisionPolicy::Accurate, 4.0}}) {
        const double bound = c * (nd * kEps + nd * nd * kEps * kEps * kappa * kappa) * exactVar;
        CHECK(std::abs(*variance(x, VarianceKind::Sample, policy) - exactVar) <= bound);
    }

    // 누적 통계(Welford 갱신)와 merge: 갱신 알고리즘의 한계는 분산 상대 오차 ≤ n·κ·ε, 평균 오차 ≤ n·ε·|x̄|
    // (Chan · Golub · LeVeque 1983, "updating algorithm"). 2-패스보다 한 차수 약한 한계다 — NUMERICS.md 에 문서화.
    RunningStatistics<double> all, left, right;
    for (std::size_t i = 0; i < n; ++i) {
        all.add(x[i]);
        (i < 3000 ? left : right).add(x[i]);
    }
    left.merge(right);
    for (const auto* rs : {&all, &left}) {
        CHECK(rs->count() == n);
        CHECK(std::abs(rs->mean() - exactMean) <= nd * kEps * exactMean);
        CHECK(std::abs(*rs->variance() - exactVar) <= nd * kappa * kEps * exactVar);
    }
    // 실제 오차를 기록용으로 출력 (한계 대비 여유 확인)
    MESSAGE("mean(Balanced) err=" << std::abs(*mean(x) - exactMean) << " var(Balanced) relerr="
                                  << std::abs(*variance(x) - exactVar) / exactVar << " welford var relerr="
                                  << std::abs(*all.variance() - exactVar) / exactVar << " kappa=" << kappa);
}

TEST_CASE("Linear regression recovers exact coefficients on noiseless data") {
    // y = 3 - 0.25x 를 x ∈ [0, 1000) 에서. 잔차가 0 이므로 계수 오차는 κ(설계행렬)·ε 수준.
    Random rng(0x1e9);
    std::vector<double> xs(500), ys(500);
    for (std::size_t i = 0; i < xs.size(); ++i) {
        xs[i] = rng.uniform(0.0, 1000.0);
        ys[i] = 3.0 - 0.25 * xs[i];
    }
    auto fit = linearRegression(xs, ys);
    REQUIRE(fit);
    CHECK(std::abs(fit->slope + 0.25) <= 1e-13);
    CHECK(std::abs(fit->intercept - 3.0) <= 1e-10);
    CHECK(fit->rSquared == doctest::Approx(1.0).epsilon(1e-14));
}

TEST_CASE("Summation: compensated sum against long double on mixed magnitudes") {
    // Neumaier: |S - Ŝ| <= 2ε|S| + O(nε²)Σ|xᵢ|. 부호와 크기(1e-8 ~ 1e8)가 섞인 데이터.
    Random rng(0x5a5a);
    std::vector<double> v(1 << 16);
    long double exact = 0.0L, absSum = 0.0L;
    for (auto& x : v) {
        x = rng.uniform(-1.0, 1.0) * std::pow(10.0, rng.uniform(-8.0, 8.0));
        exact += static_cast<long double>(x);
        absSum += static_cast<long double>(std::abs(x));
    }
    // long double 가 double 과 같은 플랫폼(MSVC)에서는 기준값 자체가 nε 오차를 가진다 — 그 몫을 한계에 더한다.
    const long double refErr = std::numeric_limits<long double>::epsilon() * static_cast<long double>(v.size()) * absSum;
    const double acc = sum(std::span<const double>(v), PrecisionPolicy::Accurate);
    const long double n = static_cast<long double>(v.size());
    const long double eps = static_cast<long double>(kEps);
    CHECK(std::abs(static_cast<long double>(acc) - exact) <= 2.0L * eps * std::abs(exact) + n * eps * eps * absSum + refErr);
}

TEST_CASE("Geometry: regular polygon area and perimeter, also far from the origin") {
    // 원점 이동 후 Neumaier 합이므로 넓이 오차는 좌표 표현 오차(ulp(offset))가 지배한다.
    for (int n : {3, 7, 64, 1000}) {
        for (double offset : {0.0, 1e6}) {
            std::vector<Point2<double>> poly;
            for (int i = 0; i < n; ++i) {
                const double t = 2.0 * std::numbers::pi * i / n;
                poly.push_back(Point2<double>{offset + std::cos(t), offset + std::sin(t)});
            }
            const double area = 0.5 * n * std::sin(2.0 * std::numbers::pi / n);
            const double perim = 2.0 * n * std::sin(std::numbers::pi / n);
            // 좌표 오차 δ = ulp(offset+1) 이 넓이에 주는 영향 <= 둘레 · δ, 둘레에 주는 영향 <= 2nδ
            const double delta = offset == 0.0 ? kEps : std::nextafter(offset + 1.0, 2e6) - (offset + 1.0);
            const std::span<const Point2<double>> s(poly);
            CHECK(std::abs(polygonArea(s) - area) <= 16.0 * n * kEps * area + perim * delta);
            CHECK(std::abs(polygonPerimeter(s) - perim) <= 16.0 * n * kEps * perim + 2.0 * n * delta);
        }
    }
}
