// 단순 선형 회귀 구현 (float · double · long double). statistics/Regression.hpp 참고.
#include <mathoryta/statistics/Regression.hpp>

#include <cmath>
#include <limits>

#include <mathoryta/base/Summation.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE::detail {

template <StandardReal T>
MathResult<LinearFit<T>> linearRegression(std::span<const T> x, std::span<const T> y, PrecisionPolicy policy) noexcept {
    if (x.size() != y.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "linearRegression: x and y differ in length");
    }
    if (x.size() < 2) {
        return makeMathError(x.empty() ? MathErrorCode::EmptyInput : MathErrorCode::InsufficientData,
                             "linearRegression: needs n >= 2");
    }
    const std::size_t count = x.size();
    const T n = static_cast<T>(count);
    const T mx = sum(x, policy) / n;
    const T my = sum(y, policy) / n;
    const T sxx = sumIndexed<T>(count, [&](std::size_t i) { const T d = x[i] - mx; return d * d; }, policy);
    const T sxy = sumIndexed<T>(count, [&](std::size_t i) { return (x[i] - mx) * (y[i] - my); }, policy);
    const T syy = sumIndexed<T>(count, [&](std::size_t i) { const T d = y[i] - my; return d * d; }, policy);
    if (sxx == T(0)) {
        return makeMathError(MathErrorCode::DomainError, "linearRegression: x has zero variance");
    }
    LinearFit<T> fit;
    fit.count = count;
    fit.slope = sxy / sxx;
    fit.intercept = my - fit.slope * mx;
    const T ssres = sumIndexed<T>(count, [&](std::size_t i) {
        const T r = y[i] - (fit.intercept + fit.slope * x[i]);
        return r * r;
    }, policy);
    fit.rSquared = syy == T(0) ? T(1) : T(1) - ssres / syy;
    fit.residualStandardError = count > 2 ? std::sqrt(ssres / (n - T(2))) : std::numeric_limits<T>::quiet_NaN();
    return fit;
}

template MathResult<LinearFit<float>> linearRegression<float>(std::span<const float>, std::span<const float>, PrecisionPolicy) noexcept;
template MathResult<LinearFit<double>> linearRegression<double>(std::span<const double>, std::span<const double>,
                                                                PrecisionPolicy) noexcept;
template MathResult<LinearFit<long double>> linearRegression<long double>(std::span<const long double>, std::span<const long double>,
                                                                          PrecisionPolicy) noexcept;

} // namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE::detail
