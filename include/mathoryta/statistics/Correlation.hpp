#pragma once
// 공분산 · 상관 · 순위 (Statistics 모듈). docs/algorithms/STATISTICS.md
//
//   covariance(x, y, kind)          2-패스 (평균을 먼저 빼고 곱의 합)
//   pearson(x, y)                   Σdxdy / √(Σdx² Σdy²), [−1, 1] 로 자른다. 한쪽 분산이 0 이면 DomainError
//   spearman(x, y)                  평균 순위 (동순위 = 순위의 평균) 의 피어슨 상관
//   ranks(x)                        1 부터 시작하는 평균 순위
//   covarianceMatrix(data, kind)    data: 행 = 관측, 열 = 변수 (MatrixView — 아무 저장 순서) → p × p
//   correlationMatrix(data)         피어슨 상관 행렬 (대각 = 1)
//
// 길이가 다르면 DimensionMismatch, 비어 있으면 EmptyInput, 표본 공분산에 n < 2 면 InsufficientData.
// 순위 · 스피어만은 NaN 이 있으면 NonFiniteInput.
// 시간 O(n) (공분산 · 피어슨), O(n log n) (순위), O(n·p²) (공분산 행렬).
// 스레드 안전: 순수 함수.

#include <span>
#include <vector>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/base/Policy.hpp>
#include <mathoryta/linalg/DynamicMatrix.hpp>
#include <mathoryta/linalg/MatrixView.hpp>
#include <mathoryta/statistics/Descriptive.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

namespace detail {
template <StandardReal T> MathResult<T> covariance(std::span<const T>, std::span<const T>, VarianceKind, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<T> pearson(std::span<const T>, std::span<const T>, PrecisionPolicy) noexcept;
template <StandardReal T> MathResult<T> spearman(std::span<const T>, std::span<const T>);
template <StandardReal T> MathResult<std::vector<T>> ranks(std::span<const T>);
template <StandardReal T> MathResult<DynamicMatrix<T>> covarianceMatrix(MatrixView<const T>, VarianceKind, PrecisionPolicy);
template <StandardReal T> MathResult<DynamicMatrix<T>> correlationMatrix(MatrixView<const T>, PrecisionPolicy);
} // namespace detail

template <RealRange X, RealRange Y>
    requires std::same_as<RangeReal<X>, RangeReal<Y>>
[[nodiscard]] auto covariance(const X& x, const Y& y, VarianceKind kind = VarianceKind::Sample,
                              PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::covariance(asConstSpan(x), asConstSpan(y), kind, policy);
}

template <RealRange X, RealRange Y>
    requires std::same_as<RangeReal<X>, RangeReal<Y>>
[[nodiscard]] auto pearson(const X& x, const Y& y, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return detail::pearson(asConstSpan(x), asConstSpan(y), policy);
}

template <RealRange X, RealRange Y>
    requires std::same_as<RangeReal<X>, RangeReal<Y>>
[[nodiscard]] auto spearman(const X& x, const Y& y) {
    return detail::spearman(asConstSpan(x), asConstSpan(y));
}

template <RealRange X>
[[nodiscard]] auto ranks(const X& x) {
    return detail::ranks(asConstSpan(x));
}

template <class T>
    requires StandardReal<std::remove_const_t<T>>
[[nodiscard]] auto covarianceMatrix(MatrixView<T> data, VarianceKind kind = VarianceKind::Sample,
                                    PrecisionPolicy policy = PrecisionPolicy::Balanced) {
    return detail::covarianceMatrix(MatrixView<const std::remove_const_t<T>>(data), kind, policy);
}

template <class T>
    requires StandardReal<std::remove_const_t<T>>
[[nodiscard]] auto correlationMatrix(MatrixView<T> data, PrecisionPolicy policy = PrecisionPolicy::Balanced) {
    return detail::correlationMatrix(MatrixView<const std::remove_const_t<T>>(data), policy);
}

} // namespace mathoryta
