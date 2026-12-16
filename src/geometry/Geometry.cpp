// 다각형 알고리즘의 컴파일된 인스턴스 (float · double · long double). geometry/Measure.hpp 참고.
#include <mathoryta/geometry/Measure.hpp>

#include <mathoryta/base/Summation.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <StandardReal T>
T polygonSignedArea(std::span<const Point2<T>> polygon) noexcept {
    const std::size_t n = polygon.size();
    if (n < 3) {
        return T(0);
    }
    // 첫 꼭짓점을 원점으로 옮겨 (큰 좌표의 상쇄 오차 감소) 삼각형 부채꼴 합. 보상 합으로 누적.
    const Point2<T> o = polygon[0];
    NeumaierSum<T> acc;
    for (std::size_t i = 1; i + 1 < n; ++i) {
        const Point2<T> a = polygon[i] - o;
        const Point2<T> b = polygon[i + 1] - o;
        acc.add(cross(a, b));
    }
    return acc.value() / T(2);
}

template <StandardReal T>
T polygonArea(std::span<const Point2<T>> polygon) noexcept {
    return std::abs(polygonSignedArea(polygon));
}

template <StandardReal T>
T polygonPerimeter(std::span<const Point2<T>> polygon) noexcept {
    const std::size_t n = polygon.size();
    if (n < 2) {
        return T(0);
    }
    NeumaierSum<T> acc;
    for (std::size_t i = 0; i < n; ++i) {
        acc.add(distance(polygon[i], polygon[(i + 1) % n]));
    }
    return acc.value();
}

template <StandardReal T>
MathResult<Point2<T>> polygonCentroid(std::span<const Point2<T>> polygon) noexcept {
    const std::size_t n = polygon.size();
    if (n < 3) {
        return makeMathError(MathErrorCode::InsufficientData, "polygonCentroid: needs at least 3 vertices");
    }
    const Point2<T> o = polygon[0];
    NeumaierSum<T> area2;
    NeumaierSum<T> cx;
    NeumaierSum<T> cy;
    for (std::size_t i = 1; i + 1 < n; ++i) {
        const Point2<T> a = polygon[i] - o;
        const Point2<T> b = polygon[i + 1] - o;
        const T c = cross(a, b);
        area2.add(c);
        cx.add((a[0] + b[0]) * c);
        cy.add((a[1] + b[1]) * c);
    }
    const T a2 = area2.value();
    if (a2 == T(0) || !std::isfinite(a2)) {
        return makeMathError(MathErrorCode::DomainError, "polygonCentroid: zero-area polygon");
    }
    // 삼각형 (o, a, b) 의 중심 = (o + a + b) / 3 — o 를 원점으로 옮겼으므로 (a + b) / 3
    return Point2<T>{o[0] + cx.value() / (T(3) * a2), o[1] + cy.value() / (T(3) * a2)};
}

template <StandardReal T>
bool pointInPolygon(std::span<const Point2<T>> polygon, const Point2<T>& p) noexcept {
    const std::size_t n = polygon.size();
    if (n < 3) {
        return false;
    }
    bool inside = false;
    for (std::size_t i = 0, j = n - 1; i < n; j = i++) {
        const Point2<T>& a = polygon[i];
        const Point2<T>& b = polygon[j];
        if ((a[1] > p[1]) != (b[1] > p[1])) {
            const T xCross = a[0] + (p[1] - a[1]) * (b[0] - a[0]) / (b[1] - a[1]);
            if (p[0] < xCross) {
                inside = !inside;
            }
        }
    }
    return inside;
}

template <StandardReal T>
bool isConvex(std::span<const Point2<T>> polygon) noexcept {
    const std::size_t n = polygon.size();
    if (n < 3) {
        return false;
    }
    int sign = 0;
    T turning = T(0);
    for (std::size_t i = 0; i < n; ++i) {
        const Point2<T>& a = polygon[i];
        const Point2<T>& b = polygon[(i + 1) % n];
        const Point2<T>& c = polygon[(i + 2) % n];
        const T o = orient2d(a, b, c);
        if (o != T(0)) {
            const int s = o > T(0) ? 1 : -1;
            if (sign == 0) {
                sign = s;
            } else if (s != sign) {
                return false;
            }
        }
        // 방향 각의 누적 — 자기 교차 (별 모양) 다각형은 2π 를 넘게 돈다
        turning += std::atan2(cross(b - a, c - b), dot(b - a, c - b));
    }
    if (sign == 0) {
        return false; // 모든 점이 한 직선 위
    }
    constexpr T twoPi = T(2) * std::numbers::pi_v<T>;
    return std::abs(std::abs(turning) - twoPi) <= T(1e-3) * twoPi;
}

#define MATHORYTA_GEOMETRY_INSTANTIATE(T)                                                       \
    template T polygonSignedArea<T>(std::span<const Point2<T>>) noexcept;                       \
    template T polygonArea<T>(std::span<const Point2<T>>) noexcept;                             \
    template T polygonPerimeter<T>(std::span<const Point2<T>>) noexcept;                        \
    template MathResult<Point2<T>> polygonCentroid<T>(std::span<const Point2<T>>) noexcept;     \
    template bool pointInPolygon<T>(std::span<const Point2<T>>, const Point2<T>&) noexcept;     \
    template bool isConvex<T>(std::span<const Point2<T>>) noexcept;
MATHORYTA_GEOMETRY_INSTANTIATE(float)
MATHORYTA_GEOMETRY_INSTANTIATE(double)
MATHORYTA_GEOMETRY_INSTANTIATE(long double)
#undef MATHORYTA_GEOMETRY_INSTANTIATE

} // namespace mathoryta
