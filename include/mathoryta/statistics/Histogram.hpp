#pragma once
// 히스토그램 (Statistics 모듈).
//
// Histogram<T>: [lower, upper] 를 binCount 개의 같은 폭 구간으로 나눈 도수.
//   - 구간 i = [lower + i·w, lower + (i+1)·w), 마지막 구간만 upper 를 포함한다 (NumPy 와 같다).
//   - 범위 밖 값은 below · above 에, NaN 은 nonFinite 에 센다 (±Inf 는 below · above).
//
//   auto h = mathoryta::histogram(values, 10, 0.0, 1.0);    // MathResult<Histogram<double>>
//   auto h2 = mathoryta::histogram(values, 10);             // 유한한 최소 · 최대로 범위를 정한다
//
// 스레드 안전: 값 타입 · 순수 함수.

#include <cstddef>
#include <numeric>
#include <vector>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/statistics/Descriptive.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <StandardReal T>
struct Histogram {
    T lower = T(0);
    T upper = T(0);
    std::vector<std::size_t> counts;
    std::size_t below = 0;
    std::size_t above = 0;
    std::size_t nonFinite = 0;

    [[nodiscard]] std::size_t binCount() const noexcept { return counts.size(); }
    [[nodiscard]] T binWidth() const noexcept { return counts.empty() ? T(0) : (upper - lower) / static_cast<T>(counts.size()); }
    [[nodiscard]] T binLower(std::size_t i) const noexcept { return lower + binWidth() * static_cast<T>(i); }
    [[nodiscard]] T binUpper(std::size_t i) const noexcept {
        return i + 1 == counts.size() ? upper : lower + binWidth() * static_cast<T>(i + 1);
    }
    // 구간 안에 든 값의 수 (below · above · nonFinite 제외)
    [[nodiscard]] std::size_t total() const noexcept { return std::accumulate(counts.begin(), counts.end(), std::size_t{0}); }
};

namespace detail {
template <StandardReal T> MathResult<Histogram<T>> histogram(std::span<const T>, std::size_t, T, T);
template <StandardReal T> MathResult<Histogram<T>> histogramAuto(std::span<const T>, std::size_t);
} // namespace detail

// binCount = 0, lower >= upper, 경계가 유한하지 않으면 InvalidArgument
template <RealRange R>
[[nodiscard]] auto histogram(const R& values, std::size_t binCount, std::type_identity_t<RangeReal<R>> lower,
                             std::type_identity_t<RangeReal<R>> upper) {
    return detail::histogram(asConstSpan(values), binCount, lower, upper);
}

// 범위 = 유한한 값의 [min, max] (모두 같으면 [v − 0.5, v + 0.5]). 유한한 값이 없으면 EmptyInput.
template <RealRange R>
[[nodiscard]] auto histogram(const R& values, std::size_t binCount) {
    return detail::histogramAuto(asConstSpan(values), binCount);
}

} // namespace mathoryta
