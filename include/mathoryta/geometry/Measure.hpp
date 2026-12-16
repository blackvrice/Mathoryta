#pragma once
// 넓이 · 부피 · 무게중심 좌표 · 다각형 · 기하 술어 (Geometry 모듈). docs/algorithms/GEOMETRY.md
//
//   area(Triangle2/3) · signedArea(Triangle2) · area(Circle) · circumference(Circle) · area(Rectangle) · area(Ellipse)
//   surfaceArea(Sphere) · volume(Sphere) · volume(Aabb3) · surfaceArea(Aabb3) · signedVolume(사면체)
//   barycentric(Triangle, p)                     → MathResult<FixedVector<T, 3>> (u, v, w), p = u·a + v·b + w·c
//   polygonSignedArea · polygonArea · polygonPerimeter · polygonCentroid · pointInPolygon · isConvex  (컴파일됨)
//   orient2d · orient3d · inCircle · orientation · pointInTriangle
//
// 술어는 부동소수점으로 그대로 계산한다 (빠르지만 거의 퇴화한 입력에서 부호가 틀릴 수 있다).
// Shewchuk 식 적응 정밀 술어는 v0.10 (ROADMAP). orientation() 은 허용 오차 안이면 Collinear.
// 다각형: 꼭짓점 순서대로, 마지막 점에서 첫 점으로 닫힌다 (반복하지 않는다). 자기 교차 다각형의 넓이는 부호 있는 합.
//
// 스레드 안전: 순수 함수.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/geometry/Primitives.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

// --- 술어 ----------------------------------------------------------------------------

// (b − a) × (c − a). 양수: a, b, c 가 반시계, 0: 한 직선
template <Real T>
[[nodiscard]] constexpr T orient2d(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c) noexcept {
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
}

// (b − a) · ((c − a) × (d − a)). 양수: d 가 반시계 삼각형 abc 의 법선 쪽 (오른손)
template <Real T>
[[nodiscard]] constexpr T orient3d(const Point3<T>& a, const Point3<T>& b, const Point3<T>& c, const Point3<T>& d) noexcept {
    return dot(d - a, cross(b - a, c - a));
}

// 양수: d 가 반시계 삼각형 abc 의 외접원 안
template <Real T>
[[nodiscard]] constexpr T inCircle(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c, const Point2<T>& d) noexcept {
    const T adx = a[0] - d[0], ady = a[1] - d[1];
    const T bdx = b[0] - d[0], bdy = b[1] - d[1];
    const T cdx = c[0] - d[0], cdy = c[1] - d[1];
    const T ad = adx * adx + ady * ady;
    const T bd = bdx * bdx + bdy * bdy;
    const T cd = cdx * cdx + cdy * cdy;
    return adx * (bdy * cd - bd * cdy) - ady * (bdx * cd - bd * cdx) + ad * (bdx * cdy - bdy * cdx);
}

enum class Orientation : int {
    Clockwise = -1,
    Collinear = 0,
    CounterClockwise = 1,
};

// |orient2d| <= tolerance · (|b − a|·|c − a|) 이면 Collinear
template <Real T>
[[nodiscard]] Orientation orientation(const Point2<T>& a, const Point2<T>& b, const Point2<T>& c,
                                      T relativeTolerance = std::numeric_limits<T>::epsilon() * T(8)) noexcept {
    const T o = orient2d(a, b, c);
    const T scale = stableNorm(b - a) * stableNorm(c - a);
    if (std::abs(o) <= relativeTolerance * scale) {
        return Orientation::Collinear;
    }
    return o > T(0) ? Orientation::CounterClockwise : Orientation::Clockwise;
}

// 경계 포함. 꼭짓점 순서 (시계 · 반시계) 와 상관없다.
template <Real T>
[[nodiscard]] constexpr bool pointInTriangle(const Triangle<T, 2>& t, const Point2<T>& p) noexcept {
    const T d1 = orient2d(t.a, t.b, p);
    const T d2 = orient2d(t.b, t.c, p);
    const T d3 = orient2d(t.c, t.a, p);
    const bool hasNeg = d1 < T(0) || d2 < T(0) || d3 < T(0);
    const bool hasPos = d1 > T(0) || d2 > T(0) || d3 > T(0);
    return !(hasNeg && hasPos);
}

// 두 2 차원 선분이 만나는가 (끝점 접촉 · 겹침 포함)
template <Real T>
[[nodiscard]] constexpr bool segmentsIntersect(const Segment<T, 2>& s1, const Segment<T, 2>& s2) noexcept {
    auto onSegment = [](const Point2<T>& p, const Point2<T>& q, const Point2<T>& r) {
        return std::min(p[0], r[0]) <= q[0] && q[0] <= std::max(p[0], r[0]) && std::min(p[1], r[1]) <= q[1] &&
               q[1] <= std::max(p[1], r[1]);
    };
    auto sign = [](T v) { return v > T(0) ? 1 : (v < T(0) ? -1 : 0); };
    const int o1 = sign(orient2d(s1.a, s1.b, s2.a));
    const int o2 = sign(orient2d(s1.a, s1.b, s2.b));
    const int o3 = sign(orient2d(s2.a, s2.b, s1.a));
    const int o4 = sign(orient2d(s2.a, s2.b, s1.b));
    if (o1 != o2 && o3 != o4) {
        return true;
    }
    return (o1 == 0 && onSegment(s1.a, s2.a, s1.b)) || (o2 == 0 && onSegment(s1.a, s2.b, s1.b)) ||
           (o3 == 0 && onSegment(s2.a, s1.a, s2.b)) || (o4 == 0 && onSegment(s2.a, s1.b, s2.b));
}

// --- 넓이 · 부피 -----------------------------------------------------------------------

template <Real T>
[[nodiscard]] constexpr T signedArea(const Triangle<T, 2>& t) noexcept {
    return orient2d(t.a, t.b, t.c) / T(2);
}

template <Real T>
[[nodiscard]] T area(const Triangle<T, 2>& t) noexcept {
    return std::abs(signedArea(t));
}

template <Real T>
[[nodiscard]] T area(const Triangle<T, 3>& t) noexcept {
    return stableNorm(cross(t.b - t.a, t.c - t.a)) / T(2);
}

template <Real T>
[[nodiscard]] constexpr T area(const Circle<T>& c) noexcept {
    return std::numbers::pi_v<T> * c.radius * c.radius;
}

template <Real T>
[[nodiscard]] constexpr T circumference(const Circle<T>& c) noexcept {
    return T(2) * std::numbers::pi_v<T> * c.radius;
}

template <Real T>
[[nodiscard]] constexpr T area(const Ellipse<T>& e) noexcept {
    return std::numbers::pi_v<T> * e.semiAxisA * e.semiAxisB;
}

template <Real T>
[[nodiscard]] constexpr T area(const Rectangle<T>& r) noexcept {
    return r.isEmpty() ? T(0) : (r.max[0] - r.min[0]) * (r.max[1] - r.min[1]);
}

template <Real T>
[[nodiscard]] constexpr T surfaceArea(const Sphere<T>& s) noexcept {
    return T(4) * std::numbers::pi_v<T> * s.radius * s.radius;
}

template <Real T>
[[nodiscard]] constexpr T volume(const Sphere<T>& s) noexcept {
    return T(4) / T(3) * std::numbers::pi_v<T> * s.radius * s.radius * s.radius;
}

template <Real T>
[[nodiscard]] constexpr T volume(const Aabb<T, 3>& b) noexcept {
    if (b.isEmpty()) {
        return T(0);
    }
    const auto s = b.size();
    return s[0] * s[1] * s[2];
}

template <Real T>
[[nodiscard]] constexpr T surfaceArea(const Aabb<T, 3>& b) noexcept {
    if (b.isEmpty()) {
        return T(0);
    }
    const auto s = b.size();
    return T(2) * (s[0] * s[1] + s[1] * s[2] + s[2] * s[0]);
}

// 사면체 abcd 의 부호 있는 부피 = orient3d / 6
template <Real T>
[[nodiscard]] constexpr T signedVolume(const Point3<T>& a, const Point3<T>& b, const Point3<T>& c, const Point3<T>& d) noexcept {
    return orient3d(a, b, c, d) / T(6);
}

// 무게중심 좌표 (u, v, w), p = u·a + v·b + w·c. 3 차원에서는 p 를 삼각형 평면에 투영한 점의 좌표.
// 넓이가 0 이면 DomainError.
template <Real T, std::size_t N>
[[nodiscard]] MathResult<FixedVector<T, 3>> barycentric(const Triangle<T, N>& t, const Point<T, N>& p) noexcept {
    const auto v0 = t.b - t.a;
    const auto v1 = t.c - t.a;
    const auto v2 = p - t.a;
    const T d00 = dot(v0, v0);
    const T d01 = dot(v0, v1);
    const T d11 = dot(v1, v1);
    const T d20 = dot(v2, v0);
    const T d21 = dot(v2, v1);
    const T denom = d00 * d11 - d01 * d01;
    if (!(std::abs(denom) > std::numeric_limits<T>::epsilon() * d00 * d11) || denom == T(0)) {
        return makeMathError(MathErrorCode::DomainError, "barycentric: degenerate triangle");
    }
    const T v = (d11 * d20 - d01 * d21) / denom;
    const T w = (d00 * d21 - d01 * d20) / denom;
    return FixedVector<T, 3>{T(1) - v - w, v, w};
}

// --- 다각형 (컴파일됨: float · double · long double) ----------------------------------------

// 신발끈 공식 (shoelace). 반시계면 양수. 꼭짓점 3 개 미만이면 0.
template <StandardReal T>
[[nodiscard]] T polygonSignedArea(std::span<const Point2<T>> polygon) noexcept;

template <StandardReal T>
[[nodiscard]] T polygonArea(std::span<const Point2<T>> polygon) noexcept;

template <StandardReal T>
[[nodiscard]] T polygonPerimeter(std::span<const Point2<T>> polygon) noexcept;

// 넓이 중심. 꼭짓점 3 개 미만이면 InsufficientData, 넓이가 0 이면 DomainError.
template <StandardReal T>
[[nodiscard]] MathResult<Point2<T>> polygonCentroid(std::span<const Point2<T>> polygon) noexcept;

// 짝홀 규칙 (crossing number). 경계 위의 점은 어느 쪽으로든 판정될 수 있다.
template <StandardReal T>
[[nodiscard]] bool pointInPolygon(std::span<const Point2<T>> polygon, const Point2<T>& p) noexcept;

// 단순 다각형이 볼록한가 (한 직선 위 연속 꼭짓점 허용). 꼭짓점 3 개 미만이면 false. 자기 교차 다각형은 false.
template <StandardReal T>
[[nodiscard]] bool isConvex(std::span<const Point2<T>> polygon) noexcept;

} // namespace mathoryta
