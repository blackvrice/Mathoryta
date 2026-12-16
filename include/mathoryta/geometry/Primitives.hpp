#pragma once
// 기하 기본 도형 (Geometry 모듈). docs/API.md "Geometry".
//
// 모든 도형은 실수 T · 차원 N 에 대한 값 타입 (FixedVector 기반, 인라인 저장).
//   Point<T, N>        = FixedVector<T, N>
//   Line<T, N>         origin + t·direction, t ∈ ℝ        (direction 은 단위일 필요 없음, 0 이면 퇴화)
//   Ray<T, N>          origin + t·direction, t ≥ 0
//   Segment<T, N>      a + t·(b − a), t ∈ [0, 1]
//   Plane<T>           3 차원 평면 n·x = offset (n 은 단위 벡터 — fromPointNormal · fromPoints 가 정규화)
//   Triangle<T, N>     꼭짓점 a, b, c
//   Ball<T, N>         중심 · 반지름 (Circle = Ball<T, 2>, Sphere = Ball<T, 3>)
//   Aabb<T, N>         축 정렬 상자 [min, max] (Rectangle = Aabb<T, 2>). 빈 상자는 Aabb::empty() (min > max)
//   Ellipse<T>         중심 · 반축 (a, b) · 회전 각 (라디안)
//
// 다각형은 std::span<const Point<T, 2>> (꼭짓점 순서대로, 닫는 점을 반복하지 않는다) — 소유 형식을 강제하지 않는다.
// 충돌 월드 · 강체 · 접촉 · 충돌 반응은 Dynamoryta 의 책임이다. 여기는 순수 수학만.
//
// 스레드 안전: 값 타입.

#include <cmath>
#include <cstddef>
#include <limits>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/linalg/FixedVector.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Real T, std::size_t N>
using Point = FixedVector<T, N>;
template <Real T>
using Point2 = FixedVector<T, 2>;
template <Real T>
using Point3 = FixedVector<T, 3>;

template <Real T, std::size_t N>
struct Line {
    Point<T, N> origin{};
    FixedVector<T, N> direction{};

    [[nodiscard]] constexpr Point<T, N> at(T t) const noexcept { return origin + direction * t; }
    [[nodiscard]] static constexpr Line through(const Point<T, N>& a, const Point<T, N>& b) noexcept { return {a, b - a}; }
};

template <Real T, std::size_t N>
struct Ray {
    Point<T, N> origin{};
    FixedVector<T, N> direction{};

    [[nodiscard]] constexpr Point<T, N> at(T t) const noexcept { return origin + direction * t; }
};

template <Real T, std::size_t N>
struct Segment {
    Point<T, N> a{};
    Point<T, N> b{};

    [[nodiscard]] constexpr Point<T, N> at(T t) const noexcept { return a + (b - a) * t; }
    [[nodiscard]] T length() const noexcept { return distance(a, b); }
    [[nodiscard]] constexpr Point<T, N> midpoint() const noexcept { return (a + b) * T(0.5); }
};

template <Real T>
struct Plane {
    FixedVector<T, 3> normal{T(0), T(0), T(1)}; // 단위 벡터
    T offset = T(0);                            // normal · x = offset

    // n 을 정규화한다. n 이 영벡터면 DivisionByZero.
    [[nodiscard]] static MathResult<Plane> fromPointNormal(const Point3<T>& p, const FixedVector<T, 3>& n) noexcept {
        auto un = normalize(n);
        if (!un) {
            return std::unexpected(un.error());
        }
        return Plane{*un, dot(*un, p)};
    }
    // 반시계 (오른손) 순서 a, b, c 의 평면. 세 점이 한 직선 위에 있으면 DomainError.
    [[nodiscard]] static MathResult<Plane> fromPoints(const Point3<T>& a, const Point3<T>& b, const Point3<T>& c) noexcept {
        auto un = normalize(cross(b - a, c - a));
        if (!un) {
            return makeMathError(MathErrorCode::DomainError, "Plane::fromPoints: points are collinear");
        }
        return Plane{*un, dot(*un, a)};
    }
    // 양수: normal 쪽
    [[nodiscard]] constexpr T signedDistance(const Point3<T>& p) const noexcept { return dot(normal, p) - offset; }
};

template <Real T, std::size_t N>
struct Triangle {
    Point<T, N> a{};
    Point<T, N> b{};
    Point<T, N> c{};
};

template <Real T, std::size_t N>
struct Ball {
    Point<T, N> center{};
    T radius = T(0);

    [[nodiscard]] constexpr bool contains(const Point<T, N>& p) const noexcept {
        return distanceSquared(center, p) <= radius * radius;
    }
};
template <Real T>
using Circle = Ball<T, 2>;
template <Real T>
using Sphere = Ball<T, 3>;

template <Real T, std::size_t N>
struct Aabb {
    Point<T, N> min{};
    Point<T, N> max{};

    // 아무것도 담지 않는 상자 (expand 의 시작값)
    [[nodiscard]] static constexpr Aabb empty() noexcept {
        return {Point<T, N>::filled(std::numeric_limits<T>::infinity()), Point<T, N>::filled(-std::numeric_limits<T>::infinity())};
    }
    [[nodiscard]] static constexpr Aabb fromPoints(const Point<T, N>& p, const Point<T, N>& q) noexcept {
        return {elementwiseMin(p, q), elementwiseMax(p, q)};
    }
    [[nodiscard]] constexpr bool isEmpty() const noexcept {
        for (std::size_t i = 0; i < N; ++i) {
            if (!(min[i] <= max[i])) {
                return true;
            }
        }
        return false;
    }
    [[nodiscard]] constexpr Point<T, N> center() const noexcept { return (min + max) * T(0.5); }
    [[nodiscard]] constexpr FixedVector<T, N> size() const noexcept { return max - min; }
    [[nodiscard]] constexpr FixedVector<T, N> halfExtents() const noexcept { return (max - min) * T(0.5); }
    [[nodiscard]] constexpr bool contains(const Point<T, N>& p) const noexcept {
        for (std::size_t i = 0; i < N; ++i) {
            if (!(p[i] >= min[i] && p[i] <= max[i])) {
                return false;
            }
        }
        return true;
    }
    constexpr void expand(const Point<T, N>& p) noexcept {
        min = elementwiseMin(min, p);
        max = elementwiseMax(max, p);
    }
    constexpr void expand(const Aabb& o) noexcept {
        min = elementwiseMin(min, o.min);
        max = elementwiseMax(max, o.max);
    }
};
template <Real T>
using Rectangle = Aabb<T, 2>;

template <Real T>
struct Ellipse {
    Point2<T> center{};
    T semiAxisA = T(0); // 회전 전 x 방향 반축
    T semiAxisB = T(0); // 회전 전 y 방향 반축
    T rotation = T(0);  // 라디안, 반시계

    // 점이 타원 안 (경계 포함) 인가. 반축이 0 이면 false.
    [[nodiscard]] bool contains(const Point2<T>& p) const noexcept {
        if (!(semiAxisA > T(0) && semiAxisB > T(0))) {
            return false;
        }
        const T c = std::cos(rotation), s = std::sin(rotation);
        const T dx = p[0] - center[0], dy = p[1] - center[1];
        const T u = (c * dx + s * dy) / semiAxisA;
        const T v = (-s * dx + c * dy) / semiAxisB;
        return u * u + v * v <= T(1);
    }
};

} // namespace mathoryta
