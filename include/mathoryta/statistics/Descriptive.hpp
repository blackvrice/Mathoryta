#pragma once
// 기술 통계 (Statistics 모듈). docs/API.md "Statistics", docs/algorithms/STATISTICS.md
//
// 입력은 float · double · long double 의 연속 범위 (std::vector · std::array · std::span · DynamicVector …).
// 계산은 컴파일된 바이너리 (src/statistics) 에서 한다 — 헤더의 함수는 span 으로 넘기는 얇은 포장이다.
//
//   mean · weightedMean · geometricMean · harmonicMean
//   median · mode · quantile · quantiles · percentile · minimum · maximum · range
//   variance · standardDeviation · standardError · skewness · kurtosis (초과 첨도)
//   zScores · normalizeMinMax · movingAverage · removeNonFinite
//
// 결측 · 특수값 정책 (docs/architecture/NUMERICS.md):
//   - 빈 입력 → EmptyInput. 표본 분산 · 표준편차 · 표준오차에 n < 2, 왜도 표본 보정에 n < 3, 첨도에 n < 4 → InsufficientData.
//   - 산술 통계 (평균 · 분산 · 왜도 …) 는 NaN · Inf 를 IEEE 규칙대로 전파한다 (결과가 NaN/Inf, 오류 아님).
//   - 순서 통계 (median · quantile · mode · minimum · maximum · range · normalizeMinMax · 순위) 는 NaN 이 있으면
//     NonFiniteInput — NaN 은 순서가 없다. ±Inf 는 순서가 있으므로 허용한다.
//   - 결측값을 빼려면 removeNonFinite 로 먼저 거른다 (할당).
//
// 분산: 보정 2-패스 (Chan · Golub · LeVeque 1983): Σ(x−x̄)² − (Σ(x−x̄))²/n. 1-패스 교과서 공식 (Σx² − n x̄²) 은
// 상쇄 오차로 음수가 될 수 있어 쓰지 않는다. 누적은 PrecisionPolicy (기본 Balanced = 쌍별 합).
// 분위수: Hyndman–Fan 7 형 (R · NumPy 기본) — h = (n−1)p, 선형 보간.
//
// 스레드 안전: 순수 함수.
//
//   std::vector<double> x{2, 4, 4, 4, 5, 5, 7, 9};
//   double m = *mathoryta::mean(x);                                           // 5
//   double s = *mathoryta::standardDeviation(x, mathoryta::VarianceKind::Population); // 2
//   double q = *mathoryta::quantile(x, 0.25);

#include <cmath>
#include <cstddef>
#include <ranges>
#include <span>
#include <type_traits>
#include <vector>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/base/Policy.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

enum class VarianceKind : u32 {
    Sample = 0,     // n − 1 로 나눈다 (불편 추정량). 기본값.
    Population = 1, // n 으로 나눈다
};

// float · double · long double 원소의 연속 범위
template <class R>
concept RealRange = std::ranges::contiguous_range<R> && std::ranges::sized_range<R> &&
                    StandardReal<std::remove_cv_t<std::ranges::range_value_t<R>>>;

template <RealRange R>
using RangeReal = std::remove_cv_t<std::ranges::range_value_t<R>>;

template <RealRange R>
[[nodiscard]] std::span<const RangeReal<R>> asConstSpan(const R& r) noexcept {
    return std::span<const RangeReal<R>>(std::ranges::data(r), std::ranges::size(r));
}

namespace detail {
template <StandardReal T> MathResult<T> mean(std::span<const T>, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<T> weightedMean(std::span<const T>, std::span<const T>, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<T> geometricMean(std::span<const T>, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<T> harmonicMean(std::span<const T>, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<T> median(std::span<const T>);
template <StandardReal T> MathResult<T> mode(std::span<const T>);
template <StandardReal T> MathResult<T> quantile(std::span<const T>, T);
template <StandardReal T> MathResult<std::vector<T>> quantiles(std::span<const T>, std::span<const T>);
template <StandardReal T> MathResult<T> minimum(std::span<const T>) noexcept;
template <StandardReal T> MathResult<T> maximum(std::span<const T>) noexcept;
template <StandardReal T> MathResult<T> variance(std::span<const T>, VarianceKind, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<T> skewness(std::span<const T>, VarianceKind, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<T> kurtosis(std::span<const T>, VarianceKind, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<std::vector<T>> zScores(std::span<const T>, VarianceKind, PrecisionPolicy);
template <StandardReal T> MathResult<std::vector<T>> normalizeMinMax(std::span<const T>);
template <StandardReal T> MathResult<std::vector<T>> movingAverage(std::span<const T>, std::size_t);
template <StandardReal T> std::vector<T> removeNonFinite(std::span<const T>);
} // namespace detail

template <RealRange R>
[[nodiscard]] auto mean(const R& values, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::mean(asConstSpan(values), policy);
}

// Σ wᵢxᵢ / Σ wᵢ. 가중치는 0 이상 (음수 → DomainError), 합이 0 이면 DivisionByZero, 길이가 다르면 DimensionMismatch.
template <RealRange R, RealRange W>
    requires std::same_as<RangeReal<R>, RangeReal<W>>
[[nodiscard]] auto weightedMean(const R& values, const W& weights, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::weightedMean(asConstSpan(values), asConstSpan(weights), policy);
}

// exp(mean(log x)) — 곱셈 넘침 없음. 음수 → DomainError, 0 이 있으면 0.
template <RealRange R>
[[nodiscard]] auto geometricMean(const R& values, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::geometricMean(asConstSpan(values), policy);
}

// n / Σ(1/x). 음수 → DomainError, 0 이 있으면 0.
template <RealRange R>
[[nodiscard]] auto harmonicMean(const R& values, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::harmonicMean(asConstSpan(values), policy);
}

// 중앙값 (짝수 개면 가운데 두 값의 평균). O(n) 선택 (nth_element), 사본 하나 할당.
template <RealRange R>
[[nodiscard]] auto median(const R& values) {
    return detail::median(asConstSpan(values));
}

// 최빈값 (정확히 같은 값의 개수). 동률이면 가장 작은 값. O(n log n), 사본 하나.
template <RealRange R>
[[nodiscard]] auto mode(const R& values) {
    return detail::mode(asConstSpan(values));
}

// p ∈ [0, 1] (밖이거나 NaN → DomainError). 7 형 선형 보간.
template <RealRange R>
[[nodiscard]] auto quantile(const R& values, std::type_identity_t<RangeReal<R>> p) {
    return detail::quantile(asConstSpan(values), p);
}

// 여러 분위수를 한 번의 정렬로
template <RealRange R, RealRange P>
    requires std::same_as<RangeReal<R>, RangeReal<P>>
[[nodiscard]] auto quantiles(const R& values, const P& probabilities) {
    return detail::quantiles(asConstSpan(values), asConstSpan(probabilities));
}

// percent ∈ [0, 100]
template <RealRange R>
[[nodiscard]] auto percentile(const R& values, std::type_identity_t<RangeReal<R>> percent) {
    return detail::quantile(asConstSpan(values), percent / RangeReal<R>(100));
}

template <RealRange R>
[[nodiscard]] auto minimum(const R& values) noexcept {
    return detail::minimum(asConstSpan(values));
}

template <RealRange R>
[[nodiscard]] auto maximum(const R& values) noexcept {
    return detail::maximum(asConstSpan(values));
}

// max − min
template <RealRange R>
[[nodiscard]] MathResult<RangeReal<R>> range(const R& values) noexcept {
    auto lo = detail::minimum(asConstSpan(values));
    if (!lo) {
        return lo;
    }
    auto hi = detail::maximum(asConstSpan(values));
    if (!hi) {
        return hi;
    }
    return *hi - *lo;
}

template <RealRange R>
[[nodiscard]] auto variance(const R& values, VarianceKind kind = VarianceKind::Sample,
                            PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::variance(asConstSpan(values), kind, policy);
}

template <RealRange R>
[[nodiscard]] MathResult<RangeReal<R>> standardDeviation(const R& values, VarianceKind kind = VarianceKind::Sample,
                                                         PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    auto v = detail::variance(asConstSpan(values), kind, policy);
    if (!v) {
        return v;
    }
    return std::sqrt(*v);
}

// 평균의 표준오차 s / √n (표본 표준편차)
template <RealRange R>
[[nodiscard]] MathResult<RangeReal<R>> standardError(const R& values, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    using T = RangeReal<R>;
    auto v = detail::variance(asConstSpan(values), VarianceKind::Sample, policy);
    if (!v) {
        return v;
    }
    return std::sqrt(*v / static_cast<T>(std::ranges::size(values)));
}

// Population: g₁ = m₃ / m₂^{3/2}. Sample: G₁ = g₁ · √(n(n−1)) / (n−2) (n ≥ 3). 분산이 0 이면 DomainError.
template <RealRange R>
[[nodiscard]] auto skewness(const R& values, VarianceKind kind = VarianceKind::Sample,
                            PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::skewness(asConstSpan(values), kind, policy);
}

// 초과 첨도 (정규분포 = 0). Population: g₂ = m₄/m₂² − 3. Sample: G₂ = ((n+1)g₂ + 6)(n−1)/((n−2)(n−3)) (n ≥ 4).
template <RealRange R>
[[nodiscard]] auto kurtosis(const R& values, VarianceKind kind = VarianceKind::Sample,
                            PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::kurtosis(asConstSpan(values), kind, policy);
}

// 표준화 (x − x̄) / s. 표준편차가 0 이면 DomainError.
template <RealRange R>
[[nodiscard]] auto zScores(const R& values, VarianceKind kind = VarianceKind::Sample,
                           PrecisionPolicy policy = PrecisionPolicy::Balanced) {
    return detail::zScores(asConstSpan(values), kind, policy);
}

// (x − min) / (max − min) ∈ [0, 1]. max = min 이면 DomainError.
template <RealRange R>
[[nodiscard]] auto normalizeMinMax(const R& values) {
    return detail::normalizeMinMax(asConstSpan(values));
}

// 단순 이동 평균 (길이 n − window + 1). window = 0 또는 > n 이면 InvalidArgument.
// 창마다 보상 합을 갱신한다 (새 값 더하기 · 옛 값 빼기) — 긴 계열에서도 누적 오차가 작다.
template <RealRange R>
[[nodiscard]] auto movingAverage(const R& values, std::size_t window) {
    return detail::movingAverage(asConstSpan(values), window);
}

// NaN · ±Inf 를 뺀 사본 (결측값 처리)
template <RealRange R>
[[nodiscard]] auto removeNonFinite(const R& values) {
    return detail::removeNonFinite(asConstSpan(values));
}

} // namespace mathoryta
