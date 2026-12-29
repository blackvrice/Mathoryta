#pragma once
// 보간 및 곡선 평가 유틸리티 (Algebra 모듈, v0.2.0).
//
// - 선형 보간(lerp/inverseLerp/remap), smoothstep/smootherstep, 3차 에르미트(Hermite),
//   Catmull-Rom 스플라인, 3차 베지어(Cubic Bezier) 평가 함수를 제공한다.

#include <algorithm>
#include <concepts>

#include <mathoryta/base/Base.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <std::floating_point T>
[[nodiscard]] constexpr T lerp(T a, T b, T t) noexcept {
    return a + (b - a) * t;
}

template <std::floating_point T>
[[nodiscard]] constexpr T inverseLerp(T a, T b, T value) noexcept {
    const T denom = b - a;
    if (denom == T{0}) return T{0};
    return (value - a) / denom;
}

template <std::floating_point T>
[[nodiscard]] constexpr T remap(T inMin, T inMax, T outMin, T outMax, T value) noexcept {
    return lerp(outMin, outMax, inverseLerp(inMin, inMax, value));
}

template <std::floating_point T>
[[nodiscard]] constexpr T smoothstep(T edge0, T edge1, T x) noexcept {
    const T t = std::clamp(inverseLerp(edge0, edge1, x), T{0}, T{1});
    return t * t * (T{3} - T{2} * t);
}

template <std::floating_point T>
[[nodiscard]] constexpr T smootherstep(T edge0, T edge1, T x) noexcept {
    const T t = std::clamp(inverseLerp(edge0, edge1, x), T{0}, T{1});
    return t * t * t * (t * (t * T{6} - T{15}) + T{10});
}

// 3차 에르미트 보간: 위치 p0, p1 및 접선 m0, m1
template <std::floating_point T>
[[nodiscard]] constexpr T cubicHermite(T p0, T m0, T p1, T m1, T t) noexcept {
    const T t2 = t * t;
    const T t3 = t2 * t;
    const T h00 = T{2} * t3 - T{3} * t2 + T{1};
    const T h10 = t3 - T{2} * t2 + t;
    const T h01 = T{-2} * t3 + T{3} * t2;
    const T h11 = t3 - t2;
    return h00 * p0 + h10 * m0 + h01 * p1 + h11 * m1;
}

// 균일 Catmull-Rom 스플라인 (p1 ~ p2 구간 평가, t in [0, 1])
template <std::floating_point T>
[[nodiscard]] constexpr T catmullRom(T p0, T p1, T p2, T p3, T t) noexcept {
    const T t2 = t * t;
    const T t3 = t2 * t;
    return T{0.5} * ((T{2} * p1) + (-p0 + p2) * t + (T{2} * p0 - T{5} * p1 + T{4} * p2 - p3) * t2 +
                     (-p0 + T{3} * p1 - T{3} * p2 + p3) * t3);
}

// 3차 베지어 곡선 평가
template <std::floating_point T>
[[nodiscard]] constexpr T cubicBezier(T p0, T p1, T p2, T p3, T t) noexcept {
    const T u = T{1} - t;
    const T u2 = u * u;
    const T t2 = t * t;
    return u2 * u * p0 + T{3} * u2 * t * p1 + T{3} * u * t2 * p2 + t2 * t * p3;
}

} // namespace mathoryta
