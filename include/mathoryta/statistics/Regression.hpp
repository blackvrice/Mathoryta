#pragma once
// 단순 선형 회귀 (Statistics 모듈). y ≈ intercept + slope · x (최소제곱).
//
// 2-패스: 평균을 먼저 구한 뒤 Sxy = Σ(x−x̄)(y−ȳ), Sxx = Σ(x−x̄)² — 정규 방정식 (Σx², Σxy) 의 상쇄 오차를 피한다.
//   slope = Sxy / Sxx, intercept = ȳ − slope·x̄, R² = 1 − SSres/SStot (SStot = 0 이면 1).
//   residualStandardError = √(SSres / (n − 2)) (n = 2 이면 NaN — 자유도 0).
// 오류: 길이가 다르면 DimensionMismatch, n < 2 → InsufficientData, x 의 분산이 0 → DomainError.
// 다항 · 다변량 회귀는 최소제곱 (QR, v0.2) 위에 v0.4 에서 추가한다.
//
// 스레드 안전: 순수 함수.

#include <cstddef>
#include <span>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/base/Policy.hpp>
#include <mathoryta/statistics/Descriptive.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <StandardReal T>
struct LinearFit {
    T intercept = T(0);
    T slope = T(0);
    T rSquared = T(0);
    T residualStandardError = T(0);
    std::size_t count = 0;

    [[nodiscard]] constexpr T predict(T x) const noexcept { return intercept + slope * x; }
};

namespace detail {
template <StandardReal T> MathResult<LinearFit<T>> linearRegression(std::span<const T>, std::span<const T>, PrecisionPolicy) noexcept;
} // namespace detail

template <RealRange X, RealRange Y>
    requires std::same_as<RangeReal<X>, RangeReal<Y>>
[[nodiscard]] auto linearRegression(const X& x, const Y& y, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::linearRegression(asConstSpan(x), asConstSpan(y), policy);
}

} // namespace mathoryta
