// 공분산 · 상관 · 순위 구현 (float · double · long double). statistics/Correlation.hpp 참고.
#include <mathoryta/statistics/Correlation.hpp>

#include <algorithm>
#include <cmath>
#include <numeric>

#include <mathoryta/base/Summation.hpp>

#include "statistics/StatisticsDetail.hpp"

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE::detail {

template <StandardReal T>
MathResult<T> covariance(std::span<const T> x, std::span<const T> y, VarianceKind kind, PrecisionPolicy policy) noexcept {
    if (x.size() != y.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "covariance: x and y differ in length");
    }
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "covariance: no values");
    }
    if (kind == VarianceKind::Sample && x.size() < 2) {
        return makeMathError(MathErrorCode::InsufficientData, "covariance: sample covariance needs n >= 2");
    }
    const T n = static_cast<T>(x.size());
    const T mx = sum(x, policy) / n;
    const T my = sum(y, policy) / n;
    const T sxy = sumIndexed<T>(x.size(), [&](std::size_t i) { return (x[i] - mx) * (y[i] - my); }, policy);
    return sxy / static_cast<T>(kind == VarianceKind::Sample ? x.size() - 1 : x.size());
}

template <StandardReal T>
MathResult<T> pearson(std::span<const T> x, std::span<const T> y, PrecisionPolicy policy) noexcept {
    if (x.size() != y.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "pearson: x and y differ in length");
    }
    if (x.empty()) {
        return makeMathError(MathErrorCode::EmptyInput, "pearson: no values");
    }
    if (x.size() < 2) {
        return makeMathError(MathErrorCode::InsufficientData, "pearson: needs n >= 2");
    }
    const T n = static_cast<T>(x.size());
    const T mx = sum(x, policy) / n;
    const T my = sum(y, policy) / n;
    const T sxy = sumIndexed<T>(x.size(), [&](std::size_t i) { return (x[i] - mx) * (y[i] - my); }, policy);
    const T sxx = sumIndexed<T>(x.size(), [&](std::size_t i) { const T d = x[i] - mx; return d * d; }, policy);
    const T syy = sumIndexed<T>(x.size(), [&](std::size_t i) { const T d = y[i] - my; return d * d; }, policy);
    if (std::isnan(sxy) || std::isnan(sxx) || std::isnan(syy)) {
        return std::numeric_limits<T>::quiet_NaN();
    }
    if (sxx == T(0) || syy == T(0)) {
        return makeMathError(MathErrorCode::DomainError, "pearson: zero variance");
    }
    // √sxx · √syy 로 나눈다 (sxx · syy 의 넘침 방지)
    const T r = sxy / (std::sqrt(sxx) * std::sqrt(syy));
    return std::clamp(r, T(-1), T(1));
}

template <StandardReal T>
MathResult<std::vector<T>> ranks(std::span<const T> x) {
    if (hasNaN(x)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "ranks: NaN has no order");
    }
    const std::size_t n = x.size();
    std::vector<std::size_t> order(n);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return x[a] < x[b]; });
    std::vector<T> r(n);
    for (std::size_t i = 0; i < n;) {
        std::size_t j = i + 1;
        while (j < n && x[order[j]] == x[order[i]]) {
            ++j;
        }
        // 순위 i+1 .. j 의 평균
        const T avg = (static_cast<T>(i + 1) + static_cast<T>(j)) / T(2);
        for (std::size_t k = i; k < j; ++k) {
            r[order[k]] = avg;
        }
        i = j;
    }
    return r;
}

template <StandardReal T>
MathResult<T> spearman(std::span<const T> x, std::span<const T> y) {
    if (x.size() != y.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "spearman: x and y differ in length");
    }
    auto rx = ranks(x);
    if (!rx) {
        return std::unexpected(rx.error());
    }
    auto ry = ranks(y);
    if (!ry) {
        return std::unexpected(ry.error());
    }
    return pearson(std::span<const T>(*rx), std::span<const T>(*ry), PrecisionPolicy::Balanced);
}

template <StandardReal T>
MathResult<DynamicMatrix<T>> covarianceMatrix(MatrixView<const T> data, VarianceKind kind, PrecisionPolicy policy) {
    const std::size_t n = data.rows();
    const std::size_t p = data.cols();
    if (n == 0 || p == 0) {
        return makeMathError(MathErrorCode::EmptyInput, "covarianceMatrix: no observations or variables");
    }
    if (kind == VarianceKind::Sample && n < 2) {
        return makeMathError(MathErrorCode::InsufficientData, "covarianceMatrix: sample covariance needs n >= 2");
    }
    std::vector<T> means(p);
    for (std::size_t j = 0; j < p; ++j) {
        means[j] = sumIndexed<T>(n, [&](std::size_t i) { return data(i, j); }, policy) / static_cast<T>(n);
    }
    const T denom = static_cast<T>(kind == VarianceKind::Sample ? n - 1 : n);
    DynamicMatrix<T> c(p, p);
    for (std::size_t a = 0; a < p; ++a) {
        for (std::size_t b = a; b < p; ++b) {
            const T s = sumIndexed<T>(n, [&](std::size_t i) { return (data(i, a) - means[a]) * (data(i, b) - means[b]); }, policy);
            c(a, b) = s / denom;
            c(b, a) = c(a, b);
        }
    }
    return c;
}

template <StandardReal T>
MathResult<DynamicMatrix<T>> correlationMatrix(MatrixView<const T> data, PrecisionPolicy policy) {
    auto cov = covarianceMatrix(data, VarianceKind::Sample, policy);
    if (!cov) {
        return cov;
    }
    DynamicMatrix<T>& c = *cov;
    const std::size_t p = c.rows();
    std::vector<T> sd(p);
    for (std::size_t j = 0; j < p; ++j) {
        if (!(c(j, j) > T(0))) {
            if (std::isnan(c(j, j))) {
                continue;
            }
            return makeMathError(MathErrorCode::DomainError, "correlationMatrix: a variable has zero variance");
        }
        sd[j] = std::sqrt(c(j, j));
    }
    for (std::size_t a = 0; a < p; ++a) {
        for (std::size_t b = 0; b < p; ++b) {
            c(a, b) = a == b && !std::isnan(c(a, b)) ? T(1) : std::clamp(c(a, b) / (sd[a] * sd[b]), T(-1), T(1));
        }
    }
    return cov;
}

#define MATHORYTA_STATISTICS_INSTANTIATE_CORRELATION(T)                                                                      \
    template MathResult<T> covariance<T>(std::span<const T>, std::span<const T>, VarianceKind, PrecisionPolicy) noexcept;   \
    template MathResult<T> pearson<T>(std::span<const T>, std::span<const T>, PrecisionPolicy) noexcept;                    \
    template MathResult<T> spearman<T>(std::span<const T>, std::span<const T>);                                             \
    template MathResult<std::vector<T>> ranks<T>(std::span<const T>);                                                       \
    template MathResult<DynamicMatrix<T>> covarianceMatrix<T>(MatrixView<const T>, VarianceKind, PrecisionPolicy);          \
    template MathResult<DynamicMatrix<T>> correlationMatrix<T>(MatrixView<const T>, PrecisionPolicy);
MATHORYTA_STATISTICS_INSTANTIATE_CORRELATION(float)
MATHORYTA_STATISTICS_INSTANTIATE_CORRELATION(double)
MATHORYTA_STATISTICS_INSTANTIATE_CORRELATION(long double)
#undef MATHORYTA_STATISTICS_INSTANTIATE_CORRELATION

} // namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE::detail
