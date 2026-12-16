#pragma once
// 최근접점 · 거리 · 교차 (Geometry 모듈). docs/algorithms/GEOMETRY.md
// 참고: C. Ericson, "Real-Time Collision Detection" (2005) 5 장; Möller & Trumbore (1997).
//
// 최근접점
//   closestPoint(Line/Ray/Segment, p) · closestPoint(Plane, p) · closestPoint(Aabb, p) · closestPoint(Triangle, p)
//   closestPoints(Segment, Segment) → {s, t, onFirst, onSecond}
// 거리
//   distance(p, Line/Ray/Segment/Plane(부호 있음: signedDistance)/Aabb/Triangle/Ball)
// 교차 · 겹침 (매개변수 t 는 ray.origin + t·ray.direction 기준)
//   intersect(Ray, Plane)     → optional<T>               평행 · 뒤쪽이면 nullopt
//   intersect(Ray, Ball)      → optional<T>               시작점이 안이면 0
//   intersect(Ray, Aabb)      → optional<RayInterval<T>>  슬랩 방법, [tEnter, tExit] (tEnter ≥ 0)
//   intersect(Ray, Triangle3) → optional<TriangleHit<T>>  양면, 무게중심 (u, v)
//   intersect(Segment3, Plane)→ optional<T>               t ∈ [0, 1]
//   intersect(Line2, Line2)   → optional<Point2>          평행 (또는 일치) 이면 nullopt
//   intersect(Plane, Plane)   → optional<Line3>
//   overlaps(Aabb, Aabb) · overlaps(Ball, Ball) · overlaps(Ball, Aabb) · segmentsIntersect(Segment2, Segment2)
//
// 퇴화 입력: 방향이 0 인 직선 · 반직선은 원점 한 점, 길이 0 인 선분은 한 점으로 다룬다 (나눗셈 없음).
// 평행 판정은 |분모| <= ε·(크기 곱) 의 상대 기준이다. 교차 경계 (정확히 모서리 위) 는 부동소수점 오차로 어느 쪽이든
// 될 수 있다 — 정확한 판정이 필요하면 정밀 술어 (v0.10) 를 쓴다.
//
// 스레드 안전: 순수 함수.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <utility>

#include <mathoryta/geometry/Primitives.hpp>
#include <mathoryta/linalg/FixedVector.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

// =====================================================================================================
// 최근접점
// =====================================================================================================

template <Real T, std::size_t N>
[[nodiscard]] constexpr T closestParameter(const Line<T, N>& line, const Point<T, N>& p) noexcept {
    const T dd = dot(line.direction, line.direction);
    return dd == T(0) ? T(0) : dot(p - line.origin, line.direction) / dd;
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr Point<T, N> closestPoint(const Line<T, N>& line, const Point<T, N>& p) noexcept {
    return line.at(closestParameter(line, p));
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr Point<T, N> closestPoint(const Ray<T, N>& ray, const Point<T, N>& p) noexcept {
    const T t = closestParameter(Line<T, N>{ray.origin, ray.direction}, p);
    return ray.at(t < T(0) ? T(0) : t);
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr T closestParameter(const Segment<T, N>& s, const Point<T, N>& p) noexcept {
    const T t = closestParameter(Line<T, N>{s.a, s.b - s.a}, p);
    return std::clamp(t, T(0), T(1));
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr Point<T, N> closestPoint(const Segment<T, N>& s, const Point<T, N>& p) noexcept {
    return s.at(closestParameter(s, p));
}

template <Real T>
[[nodiscard]] constexpr Point3<T> closestPoint(const Plane<T>& plane, const Point3<T>& p) noexcept {
    return p - plane.normal * plane.signedDistance(p);
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr Point<T, N> closestPoint(const Aabb<T, N>& box, const Point<T, N>& p) noexcept {
    Point<T, N> r;
    for (std::size_t i = 0; i < N; ++i) {
        r[i] = std::clamp(p[i], box.min[i], box.max[i]);
    }
    return r;
}

// Ericson 5.1.5 — 보로노이 영역 판정 (임의 차원, 점이 삼각형 평면 밖이어도 된다)
template <Real T, std::size_t N>
[[nodiscard]] constexpr Point<T, N> closestPoint(const Triangle<T, N>& tri, const Point<T, N>& p) noexcept {
    const auto ab = tri.b - tri.a;
    const auto ac = tri.c - tri.a;
    const auto ap = p - tri.a;
    const T d1 = dot(ab, ap);
    const T d2 = dot(ac, ap);
    if (d1 <= T(0) && d2 <= T(0)) {
        return tri.a;
    }
    const auto bp = p - tri.b;
    const T d3 = dot(ab, bp);
    const T d4 = dot(ac, bp);
    if (d3 >= T(0) && d4 <= d3) {
        return tri.b;
    }
    const T vc = d1 * d4 - d3 * d2;
    if (vc <= T(0) && d1 >= T(0) && d3 <= T(0)) {
        const T v = d1 / (d1 - d3);
        return tri.a + ab * v;
    }
    const auto cp = p - tri.c;
    const T d5 = dot(ab, cp);
    const T d6 = dot(ac, cp);
    if (d6 >= T(0) && d5 <= d6) {
        return tri.c;
    }
    const T vb = d5 * d2 - d1 * d6;
    if (vb <= T(0) && d2 >= T(0) && d6 <= T(0)) {
        const T w = d2 / (d2 - d6);
        return tri.a + ac * w;
    }
    const T va = d3 * d6 - d5 * d4;
    if (va <= T(0) && (d4 - d3) >= T(0) && (d5 - d6) >= T(0)) {
        const T w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
        return tri.b + (tri.c - tri.b) * w;
    }
    const T denom = va + vb + vc;
    if (denom == T(0)) {
        // 퇴화 (넓이 0) 삼각형: 세 변 중 가장 가까운 점
        const Point<T, N> c1 = closestPoint(Segment<T, N>{tri.a, tri.b}, p);
        const Point<T, N> c2 = closestPoint(Segment<T, N>{tri.b, tri.c}, p);
        const Point<T, N> c3 = closestPoint(Segment<T, N>{tri.c, tri.a}, p);
        const T e1 = distanceSquared(c1, p), e2 = distanceSquared(c2, p), e3 = distanceSquared(c3, p);
        return e1 <= e2 ? (e1 <= e3 ? c1 : c3) : (e2 <= e3 ? c2 : c3);
    }
    const T v = vb / denom;
    const T w = vc / denom;
    return tri.a + ab * v + ac * w;
}

template <Real T, std::size_t N>
struct SegmentClosestPoints {
    T s = T(0);              // 첫 선분의 매개변수 [0, 1]
    T t = T(0);              // 둘째 선분의 매개변수 [0, 1]
    Point<T, N> onFirst{};
    Point<T, N> onSecond{};
};

// Ericson 5.1.9. 평행하면 가능한 쌍 중 하나 (s = 0 쪽).
template <Real T, std::size_t N>
[[nodiscard]] constexpr SegmentClosestPoints<T, N> closestPoints(const Segment<T, N>& s1, const Segment<T, N>& s2) noexcept {
    const auto d1 = s1.b - s1.a;
    const auto d2 = s2.b - s2.a;
    const auto r = s1.a - s2.a;
    const T a = dot(d1, d1);
    const T e = dot(d2, d2);
    const T f = dot(d2, r);
    T s = T(0);
    T t = T(0);
    if (a == T(0) && e == T(0)) {
        // 두 선분 모두 점
    } else if (a == T(0)) {
        t = std::clamp(f / e, T(0), T(1));
    } else {
        const T c = dot(d1, r);
        if (e == T(0)) {
            s = std::clamp(-c / a, T(0), T(1));
        } else {
            const T b = dot(d1, d2);
            const T denom = a * e - b * b;
            s = denom > T(0) ? std::clamp((b * f - c * e) / denom, T(0), T(1)) : T(0);
            t = (b * s + f) / e;
            if (t < T(0)) {
                t = T(0);
                s = std::clamp(-c / a, T(0), T(1));
            } else if (t > T(1)) {
                t = T(1);
                s = std::clamp((b - c) / a, T(0), T(1));
            }
        }
    }
    return {s, t, s1.a + d1 * s, s2.a + d2 * t};
}

// =====================================================================================================
// 거리
// =====================================================================================================

template <Real T, std::size_t N>
[[nodiscard]] T distance(const Point<T, N>& p, const Line<T, N>& line) noexcept {
    return distance(p, closestPoint(line, p));
}
template <Real T, std::size_t N>
[[nodiscard]] T distance(const Point<T, N>& p, const Ray<T, N>& ray) noexcept {
    return distance(p, closestPoint(ray, p));
}
template <Real T, std::size_t N>
[[nodiscard]] T distance(const Point<T, N>& p, const Segment<T, N>& s) noexcept {
    return distance(p, closestPoint(s, p));
}
template <Real T>
[[nodiscard]] T distance(const Point3<T>& p, const Plane<T>& plane) noexcept {
    return std::abs(plane.signedDistance(p));
}
template <Real T, std::size_t N>
[[nodiscard]] T distance(const Point<T, N>& p, const Aabb<T, N>& box) noexcept {
    return distance(p, closestPoint(box, p));
}
template <Real T, std::size_t N>
[[nodiscard]] T distance(const Point<T, N>& p, const Triangle<T, N>& tri) noexcept {
    return distance(p, closestPoint(tri, p));
}
// 공 표면까지의 거리 (안쪽이면 음수)
template <Real T, std::size_t N>
[[nodiscard]] T signedDistance(const Point<T, N>& p, const Ball<T, N>& ball) noexcept {
    return distance(p, ball.center) - ball.radius;
}
template <Real T, std::size_t N>
[[nodiscard]] T distance(const Segment<T, N>& s1, const Segment<T, N>& s2) noexcept {
    const auto cp = closestPoints(s1, s2);
    return distance(cp.onFirst, cp.onSecond);
}

// =====================================================================================================
// 교차 · 겹침
// =====================================================================================================

template <Real T>
struct RayInterval {
    T enter = T(0);
    T exit = T(0);
};

template <Real T>
struct TriangleHit {
    T t = T(0); // 반직선 매개변수
    T u = T(0); // 무게중심 좌표: 점 = (1 − u − v)·a + u·b + v·c
    T v = T(0);
};

template <Real T>
[[nodiscard]] std::optional<T> intersect(const Ray<T, 3>& ray, const Plane<T>& plane) noexcept {
    const T denom = dot(plane.normal, ray.direction);
    const T scale = stableNorm(ray.direction);
    if (std::abs(denom) <= std::numeric_limits<T>::epsilon() * scale) {
        return std::nullopt;
    }
    const T t = (plane.offset - dot(plane.normal, ray.origin)) / denom;
    if (!(t >= T(0))) {
        return std::nullopt;
    }
    return t;
}

template <Real T, std::size_t N>
[[nodiscard]] std::optional<T> intersect(const Ray<T, N>& ray, const Ball<T, N>& ball) noexcept {
    const T a = dot(ray.direction, ray.direction);
    const auto m = ray.origin - ball.center;
    const T c = dot(m, m) - ball.radius * ball.radius;
    if (c <= T(0)) {
        return T(0); // 시작점이 안 (또는 표면)
    }
    if (a == T(0)) {
        return std::nullopt;
    }
    const T b = dot(m, ray.direction);
    if (b > T(0)) {
        return std::nullopt; // 멀어지는 방향
    }
    const T disc = b * b - a * c;
    if (disc < T(0)) {
        return std::nullopt;
    }
    // 상쇄 없는 형태: t = c / (−b + √disc)
    const T t = c / (-b + std::sqrt(disc));
    return t;
}

template <Real T, std::size_t N>
[[nodiscard]] std::optional<RayInterval<T>> intersect(const Ray<T, N>& ray, const Aabb<T, N>& box) noexcept {
    T tmin = T(0);
    T tmax = std::numeric_limits<T>::infinity();
    for (std::size_t i = 0; i < N; ++i) {
        const T d = ray.direction[i];
        if (d == T(0)) {
            if (ray.origin[i] < box.min[i] || ray.origin[i] > box.max[i]) {
                return std::nullopt;
            }
            continue;
        }
        const T inv = T(1) / d;
        T t1 = (box.min[i] - ray.origin[i]) * inv;
        T t2 = (box.max[i] - ray.origin[i]) * inv;
        if (t1 > t2) {
            std::swap(t1, t2);
        }
        tmin = t1 > tmin ? t1 : tmin;
        tmax = t2 < tmax ? t2 : tmax;
        if (tmin > tmax) {
            return std::nullopt;
        }
    }
    return RayInterval<T>{tmin, tmax};
}

// Möller–Trumbore, 양면. 평행 (|det| <= ε·‖e1‖‖e2‖‖d‖) 이면 nullopt.
template <Real T>
[[nodiscard]] std::optional<TriangleHit<T>> intersect(const Ray<T, 3>& ray, const Triangle<T, 3>& tri) noexcept {
    const auto e1 = tri.b - tri.a;
    const auto e2 = tri.c - tri.a;
    const auto pv = cross(ray.direction, e2);
    const T det = dot(e1, pv);
    const T scale = stableNorm(e1) * stableNorm(e2) * stableNorm(ray.direction);
    if (std::abs(det) <= std::numeric_limits<T>::epsilon() * scale || scale == T(0)) {
        return std::nullopt;
    }
    const T invDet = T(1) / det;
    const auto tv = ray.origin - tri.a;
    const T u = dot(tv, pv) * invDet;
    if (u < T(0) || u > T(1)) {
        return std::nullopt;
    }
    const auto qv = cross(tv, e1);
    const T v = dot(ray.direction, qv) * invDet;
    if (v < T(0) || u + v > T(1)) {
        return std::nullopt;
    }
    const T t = dot(e2, qv) * invDet;
    if (t < T(0)) {
        return std::nullopt;
    }
    return TriangleHit<T>{t, u, v};
}

template <Real T>
[[nodiscard]] std::optional<T> intersect(const Segment<T, 3>& s, const Plane<T>& plane) noexcept {
    const T da = plane.signedDistance(s.a);
    const T db = plane.signedDistance(s.b);
    if ((da > T(0) && db > T(0)) || (da < T(0) && db < T(0))) {
        return std::nullopt;
    }
    if (da == db) {
        return da == T(0) ? std::optional<T>(T(0)) : std::nullopt; // 선분이 평면 위 → 시작점
    }
    return da / (da - db);
}

template <Real T>
[[nodiscard]] std::optional<Point2<T>> intersect(const Line<T, 2>& l1, const Line<T, 2>& l2) noexcept {
    const T denom = cross(l1.direction, l2.direction);
    const T scale = stableNorm(l1.direction) * stableNorm(l2.direction);
    if (std::abs(denom) <= std::numeric_limits<T>::epsilon() * scale || scale == T(0)) {
        return std::nullopt;
    }
    const T t = cross(l2.origin - l1.origin, l2.direction) / denom;
    return l1.at(t);
}

// 두 평면의 교선 (방향 = n1 × n2, 원점 = 교선 위 원점에 가장 가까운 점). 평행이면 nullopt.
template <Real T>
[[nodiscard]] std::optional<Line<T, 3>> intersect(const Plane<T>& p1, const Plane<T>& p2) noexcept {
    const auto d = cross(p1.normal, p2.normal);
    const T dd = dot(d, d);
    if (dd <= std::numeric_limits<T>::epsilon() * std::numeric_limits<T>::epsilon()) {
        return std::nullopt;
    }
    const auto origin = cross(p2.normal * p1.offset - p1.normal * p2.offset, d) / dd;
    return Line<T, 3>{origin, d};
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr bool overlaps(const Aabb<T, N>& a, const Aabb<T, N>& b) noexcept {
    for (std::size_t i = 0; i < N; ++i) {
        if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) {
            return false;
        }
    }
    return !a.isEmpty() && !b.isEmpty();
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr bool overlaps(const Ball<T, N>& a, const Ball<T, N>& b) noexcept {
    const T r = a.radius + b.radius;
    return distanceSquared(a.center, b.center) <= r * r;
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr bool overlaps(const Ball<T, N>& ball, const Aabb<T, N>& box) noexcept {
    return distanceSquared(closestPoint(box, ball.center), ball.center) <= ball.radius * ball.radius;
}

} // namespace mathoryta
