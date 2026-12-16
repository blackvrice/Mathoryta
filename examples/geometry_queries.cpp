// 기하 질의: 교차 · 최근접점 · 넓이 · 방향 판정. 순수 수학 함수 — 충돌 월드 · 물리는 Dynamoryta 의 책임.
#include <mathoryta/geometry/Geometry.hpp>

#include <cstdio>
#include <vector>

int main() {
    using namespace mathoryta;
    using P3 = Point3<double>;

    const Ray<double, 3> ray{P3{0, 0, -5}, P3{0, 0, 1}};
    const Sphere<double> sphere{P3{0, 0, 0}, 1.0};
    if (auto t = intersect(ray, sphere)) {
        const auto hit = ray.at(*t);
        std::printf("ray hits sphere at t = %g -> (%g, %g, %g)\n", *t, hit[0], hit[1], hit[2]);
    }

    const Triangle<double, 3> tri{P3{0, 0, 0}, P3{1, 0, 0}, P3{0, 1, 0}};
    const auto cp = closestPoint(tri, P3{2, 2, 1});
    std::printf("closest point on triangle to (2,2,1): (%g, %g, %g), area = %g\n", cp[0], cp[1], cp[2], area(tri));

    const std::vector<Point2<double>> square{{0, 0}, {2, 0}, {2, 2}, {0, 2}};
    const std::span<const Point2<double>> s(square);
    std::printf("polygon area = %g, perimeter = %g, convex = %s, contains (1,1) = %s\n", polygonArea(s), polygonPerimeter(s),
                isConvex(s) ? "yes" : "no", pointInPolygon(s, Point2<double>{1, 1}) ? "yes" : "no");

    const double o = orient2d(Point2<double>{0, 0}, Point2<double>{1, 0}, Point2<double>{0, 1});
    std::printf("orient2d = %g (positive: counter-clockwise)\n", o);
    return 0;
}
