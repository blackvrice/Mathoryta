#pragma once
// 좌표계 변환 (Geometry 모듈).
//
//   toPolar(x, y)              → {r, θ}       θ = atan2(y, x) ∈ (−π, π]
//   fromPolar(r, θ)            → (x, y)
//   toSpherical(x, y, z)       → {r, θ, φ}    ISO 80000-2 (물리 규약): θ = 극각 (+z 에서) ∈ [0, π], φ = 방위각 ∈ (−π, π]
//   fromSpherical(r, θ, φ)
//   toCylindrical(x, y, z)     → {ρ, φ, z}
//   fromCylindrical(ρ, φ, z)
//   toRadians · toDegrees      일반 실수형 (Axiontela radians/degrees 는 f32 전용)
//
// 원점에서 각은 0 이다 (atan2(0, 0) = 0). 반지름은 hypot 으로 계산한다 (넘침 안전).
// 스레드 안전: 순수 함수.

#include <cmath>
#include <numbers>

#include <mathoryta/geometry/Primitives.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Real T>
struct PolarCoordinates {
    T radius = T(0);
    T angle = T(0);
};

template <Real T>
struct SphericalCoordinates {
    T radius = T(0);
    T polar = T(0);   // θ
    T azimuth = T(0); // φ
};

template <Real T>
struct CylindricalCoordinates {
    T radius = T(0);  // ρ
    T azimuth = T(0); // φ
    T height = T(0);  // z
};

template <Real T>
[[nodiscard]] constexpr T toRadians(T degrees) noexcept {
    return degrees * (std::numbers::pi_v<T> / T(180));
}
template <Real T>
[[nodiscard]] constexpr T toDegrees(T radians) noexcept {
    return radians * (T(180) / std::numbers::pi_v<T>);
}

template <Real T>
[[nodiscard]] PolarCoordinates<T> toPolar(const Point2<T>& p) noexcept {
    return {std::hypot(p[0], p[1]), std::atan2(p[1], p[0])};
}
template <Real T>
[[nodiscard]] Point2<T> fromPolar(const PolarCoordinates<T>& c) noexcept {
    return {c.radius * std::cos(c.angle), c.radius * std::sin(c.angle)};
}

template <Real T>
[[nodiscard]] SphericalCoordinates<T> toSpherical(const Point3<T>& p) noexcept {
    const T rxy = std::hypot(p[0], p[1]);
    return {std::hypot(rxy, p[2]), std::atan2(rxy, p[2]), std::atan2(p[1], p[0])};
}
template <Real T>
[[nodiscard]] Point3<T> fromSpherical(const SphericalCoordinates<T>& c) noexcept {
    const T s = std::sin(c.polar);
    return {c.radius * s * std::cos(c.azimuth), c.radius * s * std::sin(c.azimuth), c.radius * std::cos(c.polar)};
}

template <Real T>
[[nodiscard]] CylindricalCoordinates<T> toCylindrical(const Point3<T>& p) noexcept {
    return {std::hypot(p[0], p[1]), std::atan2(p[1], p[0]), p[2]};
}
template <Real T>
[[nodiscard]] Point3<T> fromCylindrical(const CylindricalCoordinates<T>& c) noexcept {
    return {c.radius * std::cos(c.azimuth), c.radius * std::sin(c.azimuth), c.height};
}

} // namespace mathoryta
