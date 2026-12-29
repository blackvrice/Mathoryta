#pragma once
// 수치 미분 · 수치 적분 · 이분법 근 탐색 (Algebra 모듈, v0.2.0).

#include <cmath>
#include <concepts>
#include <cstddef>

#include <mathoryta/base/Base.hpp>
#include <mathoryta/base/MathError.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

// 중앙 차분 기반 1차 수치 도함수: (f(x + h) - f(x - h)) / (2h)
template <std::floating_point T, typename Fn>
[[nodiscard]] MathResult<T> numericalDerivative(Fn&& fn, T x, T h = static_cast<T>(1e-5)) {
    if (!(h > T{0}) || !std::isfinite(h) || !std::isfinite(x)) {
        return std::unexpected(MathError{MathErrorCode::InvalidArgument, "numericalDerivative: invalid x or h"});
    }
    const T v = (fn(x + h) - fn(x - h)) / (T{2} * h);
    if (!std::isfinite(v)) {
        return std::unexpected(MathError{MathErrorCode::Overflow, "numericalDerivative: non-finite result"});
    }
    return v;
}

// 합성 사다리꼴 법칙 수치 적분
template <std::floating_point T, typename Fn>
[[nodiscard]] MathResult<T> trapezoidIntegrate(Fn&& fn, T a, T b, std::size_t intervals = 64u) {
    if (intervals == 0 || !std::isfinite(a) || !std::isfinite(b)) {
        return std::unexpected(MathError{MathErrorCode::InvalidArgument, "trapezoidIntegrate: invalid interval"});
    }
    const T h = (b - a) / static_cast<T>(intervals);
    T sum = T{0.5} * (fn(a) + fn(b));
    for (std::size_t i = 1; i < intervals; ++i) {
        sum += fn(a + h * static_cast<T>(i));
    }
    const T res = sum * h;
    if (!std::isfinite(res)) {
        return std::unexpected(MathError{MathErrorCode::Overflow, "trapezoidIntegrate: non-finite result"});
    }
    return res;
}

// 합성 심슨 법칙 수치 적분 (intervals 는 짝수로 올림)
template <std::floating_point T, typename Fn>
[[nodiscard]] MathResult<T> simpsonIntegrate(Fn&& fn, T a, T b, std::size_t intervals = 64u) {
    if (intervals == 0 || !std::isfinite(a) || !std::isfinite(b)) {
        return std::unexpected(MathError{MathErrorCode::InvalidArgument, "simpsonIntegrate: invalid interval"});
    }
    if ((intervals & 1u) != 0u) ++intervals;
    const T h = (b - a) / static_cast<T>(intervals);
    T sum = fn(a) + fn(b);
    for (std::size_t i = 1; i < intervals; ++i) {
        const T weight = ((i & 1u) != 0u) ? T{4} : T{2};
        sum += weight * fn(a + h * static_cast<T>(i));
    }
    const T res = sum * (h / T{3});
    if (!std::isfinite(res)) {
        return std::unexpected(MathError{MathErrorCode::Overflow, "simpsonIntegrate: non-finite result"});
    }
    return res;
}

// 이분법(Bisection) 근 탐색: [a, b] 구간에서 f(a)*f(b) <= 0 인 근을 찾는다.
template <std::floating_point T, typename Fn>
[[nodiscard]] MathResult<T> bisectRoot(Fn&& fn, T a, T b, T tolerance = static_cast<T>(1e-9),
                                       std::size_t maxIterations = 128u) {
    if (!(tolerance > T{0}) || maxIterations == 0 || !std::isfinite(a) || !std::isfinite(b)) {
        return std::unexpected(MathError{MathErrorCode::InvalidArgument, "bisectRoot: invalid parameters"});
    }
    T fa = fn(a);
    T fb = fn(b);
    if (fa == T{0}) return a;
    if (fb == T{0}) return b;
    if ((fa > T{0} && fb > T{0}) || (fa < T{0} && fb < T{0})) {
        return std::unexpected(MathError{MathErrorCode::DomainError, "bisectRoot: endpoints must bracket a root"});
    }
    for (std::size_t i = 0; i < maxIterations; ++i) {
        const T mid = a + (b - a) * T{0.5};
        const T fm = fn(mid);
        if (std::abs(fm) <= tolerance || std::abs(b - a) * T{0.5} <= tolerance) {
            return mid;
        }
        if ((fa < T{0} && fm < T{0}) || (fa > T{0} && fm > T{0})) {
            a = mid;
            fa = fm;
        } else {
            b = mid;
        }
    }
    return a + (b - a) * T{0.5};
}

} // namespace mathoryta
