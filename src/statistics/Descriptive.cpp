// 기술 통계 · 히스토그램 구현 (float · double · long double). statistics/Descriptive.hpp · Histogram.hpp 참고.
#include <mathoryta/statistics/Descriptive.hpp>
#include <mathoryta/statistics/Histogram.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

#include <mathoryta/base/Summation.hpp>

#include "statistics/StatisticsDetail.hpp"

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE::detail {

template <StandardReal T>
MathResult<T> mean(std::span<const T> x, PrecisionPolicy policy) noexcept {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "mean: no values");
    }
    return sum(x, policy) / static_cast<T>(x.size());
}

template <StandardReal T>
MathResult<T> weightedMean(std::span<const T> x, std::span<const T> w, PrecisionPolicy policy) noexcept {
    if (x.size() != w.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "weightedMean: values and weights differ in length");
    }
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "weightedMean: no values");
    }
    for (const T wi : w) {
        if (wi < T(0)) {
            return makeMathError(MathErrorCode::DomainError, "weightedMean: negative weight");
        }
    }
    const T wsum = sum(w, policy);
    if (wsum == T(0)) {
        return makeMathError(MathErrorCode::DivisionByZero, "weightedMean: weights sum to zero");
    }
    const T num = sumIndexed<T>(x.size(), [&](std::size_t i) { return x[i] * w[i]; }, policy);
    return num / wsum;
}

template <StandardReal T>
MathResult<T> geometricMean(std::span<const T> x, PrecisionPolicy policy) noexcept {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "geometricMean: no values");
    }
    bool zero = false;
    for (const T v : x) {
        if (v < T(0)) {
            return makeMathError(MathErrorCode::DomainError, "geometricMean: negative value");
        }
        zero = zero || v == T(0);
    }
    if (zero) {
        return T(0);
    }
    const T logMean = sumIndexed<T>(x.size(), [&](std::size_t i) { return std::log(x[i]); }, policy) / static_cast<T>(x.size());
    return std::exp(logMean);
}

template <StandardReal T>
MathResult<T> harmonicMean(std::span<const T> x, PrecisionPolicy policy) noexcept {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "harmonicMean: no values");
    }
    bool zero = false;
    for (const T v : x) {
        if (v < T(0)) {
            return makeMathError(MathErrorCode::DomainError, "harmonicMean: negative value");
        }
        zero = zero || v == T(0);
    }
    if (zero) {
        return T(0);
    }
    const T inv = sumIndexed<T>(x.size(), [&](std::size_t i) { return T(1) / x[i]; }, policy);
    return static_cast<T>(x.size()) / inv;
}

template <StandardReal T>
MathResult<T> median(std::span<const T> x) {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "median: no values");
    }
    if (hasNaN(x)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "median: NaN has no order");
    }
    std::vector<T> v(x.begin(), x.end());
    const std::size_t n = v.size();
    const auto mid = v.begin() + static_cast<std::ptrdiff_t>(n / 2);
    std::nth_element(v.begin(), mid, v.end());
    const T upper = *mid;
    if (n % 2 == 1) {
        return upper;
    }
    const T lower = *std::max_element(v.begin(), mid);
    return lower + (upper - lower) / T(2);
}

template <StandardReal T>
MathResult<T> mode(std::span<const T> x) {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "mode: no values");
    }
    if (hasNaN(x)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "mode: NaN has no order");
    }
    std::vector<T> v(x.begin(), x.end());
    std::sort(v.begin(), v.end());
    T best = v[0];
    std::size_t bestCount = 0;
    for (std::size_t i = 0; i < v.size();) {
        std::size_t j = i + 1;
        while (j < v.size() && v[j] == v[i]) {
            ++j;
        }
        if (j - i > bestCount) {
            bestCount = j - i;
            best = v[i];
        }
        i = j;
    }
    return best;
}

template <StandardReal T>
MathResult<T> quantile(std::span<const T> x, T p) {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "quantile: no values");
    }
    if (!(p >= T(0) && p <= T(1))) {
        return makeMathError(MathErrorCode::DomainError, "quantile: probability must be in [0, 1]");
    }
    if (hasNaN(x)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "quantile: NaN has no order");
    }
    std::vector<T> v(x.begin(), x.end());
    std::sort(v.begin(), v.end());
    return sortedQuantile<T>(v, p);
}

template <StandardReal T>
MathResult<std::vector<T>> quantiles(std::span<const T> x, std::span<const T> ps) {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "quantiles: no values");
    }
    for (const T p : ps) {
        if (!(p >= T(0) && p <= T(1))) {
            return makeMathError(MathErrorCode::DomainError, "quantiles: probability must be in [0, 1]");
        }
    }
    if (hasNaN(x)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "quantiles: NaN has no order");
    }
    std::vector<T> v(x.begin(), x.end());
    std::sort(v.begin(), v.end());
    std::vector<T> out;
    out.reserve(ps.size());
    for (const T p : ps) {
        out.push_back(sortedQuantile<T>(v, p));
    }
    return out;
}

template <StandardReal T>
MathResult<T> minimum(std::span<const T> x) noexcept {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "minimum: no values");
    }
    if (hasNaN(x)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "minimum: NaN has no order");
    }
    return *std::min_element(x.begin(), x.end());
}

template <StandardReal T>
MathResult<T> maximum(std::span<const T> x) noexcept {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "maximum: no values");
    }
    if (hasNaN(x)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "maximum: NaN has no order");
    }
    return *std::max_element(x.begin(), x.end());
}

template <StandardReal T>
MathResult<T> variance(std::span<const T> x, VarianceKind kind, PrecisionPolicy policy) noexcept {
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "variance: no values");
    }
    if (kind == VarianceKind::Sample && x.size() < 2) {
        return makeMathError(MathErrorCode::InsufficientData, "variance: sample variance needs n >= 2");
    }
    const CentralMoments<T> m = centralMoments<T>(x, policy, 2);
    const T denom = static_cast<T>(kind == VarianceKind::Sample ? x.size() - 1 : x.size());
    return m.m2 / denom;
}

template <StandardReal T>
MathResult<T> skewness(std::span<const T> x, VarianceKind kind, PrecisionPolicy policy) noexcept {
    const std::size_t minimumCount = kind == VarianceKind::Sample ? 3 : 1;
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "skewness: no values");
    }
    if (x.size() < minimumCount) {
        return makeMathError(MathErrorCode::InsufficientData, "skewness: sample skewness needs n >= 3");
    }
    const CentralMoments<T> m = centralMoments<T>(x, policy, 3);
    const T n = static_cast<T>(x.size());
    const T m2 = m.m2 / n;
    const T m3 = m.m3 / n;
    if (m2 == T(0)) {
        return makeMathError(MathErrorCode::DomainError, "skewness: zero variance");
    }
    const T g1 = m3 / std::pow(m2, T(1.5));
    if (kind == VarianceKind::Population) {
        return g1;
    }
    return g1 * std::sqrt(n * (n - T(1))) / (n - T(2));
}

template <StandardReal T>
MathResult<T> kurtosis(std::span<const T> x, VarianceKind kind, PrecisionPolicy policy) noexcept {
    const std::size_t minimumCount = kind == VarianceKind::Sample ? 4 : 1;
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "kurtosis: no values");
    }
    if (x.size() < minimumCount) {
        return makeMathError(MathErrorCode::InsufficientData, "kurtosis: sample kurtosis needs n >= 4");
    }
    const CentralMoments<T> m = centralMoments<T>(x, policy, 4);
    const T n = static_cast<T>(x.size());
    const T m2 = m.m2 / n;
    const T m4 = m.m4 / n;
    if (m2 == T(0)) {
        return makeMathError(MathErrorCode::DomainError, "kurtosis: zero variance");
    }
    const T g2 = m4 / (m2 * m2) - T(3);
    if (kind == VarianceKind::Population) {
        return g2;
    }
    return ((n + T(1)) * g2 + T(6)) * (n - T(1)) / ((n - T(2)) * (n - T(3)));
}

template <StandardReal T>
MathResult<std::vector<T>> zScores(std::span<const T> x, VarianceKind kind, PrecisionPolicy policy) {
    auto var = variance(x, kind, policy);
    if (!var) {
        return std::unexpected(var.error());
    }
    const T sd = std::sqrt(*var);
    if (sd == T(0)) {
        return makeMathError(MathErrorCode::DomainError, "zScores: zero standard deviation");
    }
    const T m = sum(x, policy) / static_cast<T>(x.size());
    std::vector<T> out(x.size());
    for (std::size_t i = 0; i < x.size(); ++i) {
        out[i] = (x[i] - m) / sd;
    }
    return out;
}

template <StandardReal T>
MathResult<std::vector<T>> normalizeMinMax(std::span<const T> x) {
    auto lo = minimum(x);
    if (!lo) {
        return std::unexpected(lo.error());
    }
    const T hi = *std::max_element(x.begin(), x.end());
    const T width = hi - *lo;
    if (!(width > T(0)) || !std::isfinite(width)) {
        return makeMathError(MathErrorCode::DomainError, "normalizeMinMax: range is zero or infinite");
    }
    std::vector<T> out(x.size());
    for (std::size_t i = 0; i < x.size(); ++i) {
        out[i] = (x[i] - *lo) / width;
    }
    return out;
}

template <StandardReal T>
MathResult<std::vector<T>> movingAverage(std::span<const T> x, std::size_t window) {
    if (window == 0 || window > x.size()) {
        return makeMathError(MathErrorCode::InvalidArgument, "movingAverage: window must be in [1, n]");
    }
    std::vector<T> out(x.size() - window + 1);
    NeumaierSum<T> acc;
    for (std::size_t i = 0; i < window; ++i) {
        acc.add(x[i]);
    }
    const T w = static_cast<T>(window);
    out[0] = acc.value() / w;
    for (std::size_t i = window; i < x.size(); ++i) {
        acc.add(x[i]);
        acc.add(-x[i - window]);
        out[i - window + 1] = acc.value() / w;
    }
    return out;
}

template <StandardReal T>
std::vector<T> removeNonFinite(std::span<const T> x) {
    std::vector<T> out;
    out.reserve(x.size());
    for (const T v : x) {
        if (std::isfinite(v)) {
            out.push_back(v);
        }
    }
    return out;
}

// --- 히스토그램 ---------------------------------------------------------------------

template <StandardReal T>
MathResult<Histogram<T>> histogram(std::span<const T> x, std::size_t binCount, T lower, T upper) {
    if (binCount == 0) {
        return makeMathError(MathErrorCode::InvalidArgument, "histogram: binCount must be > 0");
    }
    if (!std::isfinite(lower) || !std::isfinite(upper) || !(lower < upper)) {
        return makeMathError(MathErrorCode::InvalidArgument, "histogram: need finite lower < upper");
    }
    Histogram<T> h;
    h.lower = lower;
    h.upper = upper;
    h.counts.assign(binCount, 0);
    const T width = upper - lower;
    const T bins = static_cast<T>(binCount);
    for (const T v : x) {
        if (std::isnan(v)) {
            ++h.nonFinite;
        } else if (v < lower) {
            ++h.below;
        } else if (v > upper) {
            ++h.above;
        } else {
            std::size_t idx = static_cast<std::size_t>((v - lower) / width * bins);
            if (idx >= binCount) {
                idx = binCount - 1; // v == upper (또는 반올림)
            }
            ++h.counts[idx];
        }
    }
    return h;
}

template <StandardReal T>
MathResult<Histogram<T>> histogramAuto(std::span<const T> x, std::size_t binCount) {
    T lo = std::numeric_limits<T>::infinity();
    T hi = -std::numeric_limits<T>::infinity();
    for (const T v : x) {
        if (std::isfinite(v)) {
            lo = v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
    }
    if (!(lo <= hi)) {
        return makeMathError(MathErrorCode::EmptyInput, "histogram: no finite values");
    }
    if (lo == hi) {
        lo -= T(0.5);
        hi += T(0.5);
    }
    return histogram(x, binCount, lo, hi);
}

#define MATHORYTA_STATISTICS_INSTANTIATE_DESCRIPTIVE(T)                                                   \
    template MathResult<T> mean<T>(std::span<const T>, PrecisionPolicy) noexcept;                         \
    template MathResult<T> weightedMean<T>(std::span<const T>, std::span<const T>, PrecisionPolicy) noexcept; \
    template MathResult<T> geometricMean<T>(std::span<const T>, PrecisionPolicy) noexcept;                \
    template MathResult<T> harmonicMean<T>(std::span<const T>, PrecisionPolicy) noexcept;                 \
    template MathResult<T> median<T>(std::span<const T>);                                                 \
    template MathResult<T> mode<T>(std::span<const T>);                                                   \
    template MathResult<T> quantile<T>(std::span<const T>, T);                                            \
    template MathResult<std::vector<T>> quantiles<T>(std::span<const T>, std::span<const T>);             \
    template MathResult<T> minimum<T>(std::span<const T>) noexcept;                                       \
    template MathResult<T> maximum<T>(std::span<const T>) noexcept;                                       \
    template MathResult<T> variance<T>(std::span<const T>, VarianceKind, PrecisionPolicy) noexcept;       \
    template MathResult<T> skewness<T>(std::span<const T>, VarianceKind, PrecisionPolicy) noexcept;       \
    template MathResult<T> kurtosis<T>(std::span<const T>, VarianceKind, PrecisionPolicy) noexcept;       \
    template MathResult<std::vector<T>> zScores<T>(std::span<const T>, VarianceKind, PrecisionPolicy);    \
    template MathResult<std::vector<T>> normalizeMinMax<T>(std::span<const T>);                           \
    template MathResult<std::vector<T>> movingAverage<T>(std::span<const T>, std::size_t);                \
    template std::vector<T> removeNonFinite<T>(std::span<const T>);                                       \
    template MathResult<Histogram<T>> histogram<T>(std::span<const T>, std::size_t, T, T);                \
    template MathResult<Histogram<T>> histogramAuto<T>(std::span<const T>, std::size_t);
MATHORYTA_STATISTICS_INSTANTIATE_DESCRIPTIVE(float)
MATHORYTA_STATISTICS_INSTANTIATE_DESCRIPTIVE(double)
MATHORYTA_STATISTICS_INSTANTIATE_DESCRIPTIVE(long double)
#undef MATHORYTA_STATISTICS_INSTANTIATE_DESCRIPTIVE

} // namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE::detail
