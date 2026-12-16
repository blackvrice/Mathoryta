// Geometry 모듈 단위 시험 (Mathoryta::Geometry 만 링크).
#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <numbers>
#include <vector>

#include <mathoryta/geometry/Geometry.hpp>

using namespace mathoryta;
using P2 = Point2<double>;
using P3 = Point3<double>;

TEST_CASE("Primitives: plane construction and signed distance") {
    auto p = Plane<double>::fromPoints({0, 0, 1}, {1, 0, 1}, {0, 1, 1});
    REQUIRE(p);
    CHECK(p->normal == P3{0, 0, 1});
    CHECK(p->offset == 1.0);
    CHECK(p->signedDistance({5, 5, 3}) == 2.0);
    CHECK(Plane<double>::fromPoints({0, 0, 0}, {1, 1, 1}, {2, 2, 2}).error().code == MathErrorCode::DomainError);
    CHECK(Plane<double>::fromPointNormal({0, 0, 0}, {0, 0, 0}).error().code == MathErrorCode::DivisionByZero);
    auto q = Plane<double>::fromPointNormal({0, 0, 2}, {0, 0, 10});
    CHECK(q->normal == P3{0, 0, 1});
    CHECK(q->offset == 2.0);
}

TEST_CASE("Primitives: AABB expand, contains, empty") {
    auto box = Aabb<double, 3>::empty();
    CHECK(box.isEmpty());
    box.expand(P3{1, 2, 3});
    box.expand(P3{-1, 0, 5});
    CHECK(box.min == P3{-1, 0, 3});
    CHECK(box.max == P3{1, 2, 5});
    CHECK(box.contains({0, 1, 4}));
    CHECK_FALSE(box.contains({0, 3, 4}));
    CHECK(box.center() == P3{0, 1, 4});
    CHECK(box.halfExtents() == P3{1, 1, 1});
    CHECK(Aabb<double, 2>::fromPoints({3, 1}, {1, 4}).min == P2{1, 1});
    CHECK(Ball<double, 2>{{0, 0}, 1}.contains({0.6, 0.6}));
    Ellipse<double> e{{0, 0}, 2, 1, std::numbers::pi / 2};
    CHECK(e.contains({0, 1.9}));
    CHECK_FALSE(e.contains({1.9, 0}));
}

TEST_CASE("Closest points: line, ray, segment, plane, box") {
    Line<double, 2> line{{0, 0}, {1, 0}};
    CHECK(closestPoint(line, P2{3, 4}) == P2{3, 0});
    CHECK(distance(P2{3, 4}, line) == 4.0);
    Ray<double, 2> ray{{0, 0}, {1, 0}};
    CHECK(closestPoint(ray, P2{-3, 4}) == P2{0, 0});
    Segment<double, 2> seg{{0, 0}, {2, 0}};
    CHECK(closestPoint(seg, P2{5, 1}) == P2{2, 0});
    CHECK(distance(P2{1, 1}, seg) == 1.0);
    CHECK(closestPoint(Segment<double, 2>{{1, 1}, {1, 1}}, P2{5, 5}) == P2{1, 1}); // 퇴화 선분
    Plane<double> plane{{0, 0, 1}, 1};
    CHECK(closestPoint(plane, P3{2, 3, 5}) == P3{2, 3, 1});
    CHECK(distance(P3{2, 3, -1}, plane) == 2.0);
    Aabb<double, 3> box{{0, 0, 0}, {1, 1, 1}};
    CHECK(closestPoint(box, P3{2, 0.5, -1}) == P3{1, 0.5, 0});
    CHECK(distance(P3{0.5, 0.5, 0.5}, box) == 0.0);
}

TEST_CASE("Closest points: triangle Voronoi regions") {
    Triangle<double, 3> t{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}};
    CHECK(closestPoint(t, P3{-1, -1, 0}) == P3{0, 0, 0});  // 꼭짓점 a
    CHECK(closestPoint(t, P3{2, -1, 0}) == P3{1, 0, 0});   // 꼭짓점 b
    CHECK(closestPoint(t, P3{0.5, -1, 0}) == P3{0.5, 0, 0}); // 변 ab
    CHECK(closestPoint(t, P3{0.25, 0.25, 5}) == P3{0.25, 0.25, 0}); // 면 안
    const P3 onBc = closestPoint(t, P3{1, 1, 0});
    CHECK(onBc[0] == doctest::Approx(0.5));
    CHECK(onBc[1] == doctest::Approx(0.5));
    CHECK(distance(P3{0.25, 0.25, 2}, t) == 2.0);
    Triangle<double, 3> degenerate{{0, 0, 0}, {1, 0, 0}, {2, 0, 0}};
    CHECK(closestPoint(degenerate, P3{1.5, 1, 0}) == P3{1.5, 0, 0});
}

TEST_CASE("Closest points: segment-segment") {
    Segment<double, 3> s1{{0, 0, 0}, {1, 0, 0}};
    Segment<double, 3> s2{{0.5, -1, 1}, {0.5, 1, 1}};
    auto cp = closestPoints(s1, s2);
    CHECK(cp.onFirst == P3{0.5, 0, 0});
    CHECK(cp.onSecond == P3{0.5, 0, 1});
    CHECK(distance(s1, s2) == 1.0);
    Segment<double, 3> parallel{{0, 1, 0}, {1, 1, 0}};
    CHECK(distance(s1, parallel) == 1.0);
    Segment<double, 3> point{{3, 0, 0}, {3, 0, 0}};
    CHECK(distance(s1, point) == 2.0);
}

TEST_CASE("Intersections: ray with plane, ball, box") {
    Ray<double, 3> ray{{0, 0, 0}, {0, 0, 1}};
    CHECK(*intersect(ray, Plane<double>{{0, 0, 1}, 5}) == 5.0);
    CHECK_FALSE(intersect(ray, Plane<double>{{0, 0, 1}, -5}));            // 뒤쪽
    CHECK_FALSE(intersect(Ray<double, 3>{{0, 0, 0}, {1, 0, 0}}, Plane<double>{{0, 0, 1}, 5})); // 평행
    CHECK(*intersect(ray, Ball<double, 3>{{0, 0, 10}, 2}) == doctest::Approx(8.0));
    CHECK(*intersect(ray, Ball<double, 3>{{0, 0, 0}, 2}) == 0.0); // 안에서 시작
    CHECK_FALSE(intersect(ray, Ball<double, 3>{{5, 0, 10}, 2}));
    CHECK_FALSE(intersect(ray, Ball<double, 3>{{0, 0, -10}, 2}));
    auto hit = intersect(Ray<double, 3>{{-2, 0.5, 0.5}, {1, 0, 0}}, Aabb<double, 3>{{0, 0, 0}, {1, 1, 1}});
    REQUIRE(hit);
    CHECK(hit->enter == 2.0);
    CHECK(hit->exit == 3.0);
    CHECK_FALSE(intersect(Ray<double, 3>{{-2, 2, 0.5}, {1, 0, 0}}, Aabb<double, 3>{{0, 0, 0}, {1, 1, 1}}));
    // 축에 평행한 반직선이 슬랩 경계 위 (0 · Inf 의 NaN 을 피한다)
    auto edge = intersect(Ray<double, 3>{{-1, 1, 0.5}, {1, 0, 0}}, Aabb<double, 3>{{0, 0, 0}, {1, 1, 1}});
    REQUIRE(edge);
    CHECK(edge->enter == 1.0);
}

TEST_CASE("Intersections: ray-triangle Möller–Trumbore") {
    Triangle<double, 3> t{{0, 0, 1}, {1, 0, 1}, {0, 1, 1}};
    auto h = intersect(Ray<double, 3>{{0.25, 0.25, 0}, {0, 0, 1}}, t);
    REQUIRE(h);
    CHECK(h->t == doctest::Approx(1.0));
    CHECK(h->u == doctest::Approx(0.25));
    CHECK(h->v == doctest::Approx(0.25));
    CHECK(intersect(Ray<double, 3>{{0.25, 0.25, 2}, {0, 0, -1}}, t)); // 뒷면도 맞는다 (양면)
    CHECK_FALSE(intersect(Ray<double, 3>{{0.9, 0.9, 0}, {0, 0, 1}}, t));
    CHECK_FALSE(intersect(Ray<double, 3>{{0.25, 0.25, 0}, {1, 0, 0}}, t)); // 평행
    CHECK_FALSE(intersect(Ray<double, 3>{{0.25, 0.25, 2}, {0, 0, 1}}, t)); // 뒤쪽
}

TEST_CASE("Intersections: segment-plane, lines, planes, overlaps") {
    Plane<double> plane{{0, 0, 1}, 1};
    CHECK(*intersect(Segment<double, 3>{{0, 0, 0}, {0, 0, 4}}, plane) == 0.25);
    CHECK_FALSE(intersect(Segment<double, 3>{{0, 0, 2}, {0, 0, 4}}, plane));
    auto x = intersect(Line<double, 2>{{0, 0}, {1, 1}}, Line<double, 2>{{0, 2}, {1, -1}});
    REQUIRE(x);
    CHECK(*x == P2{1, 1});
    CHECK_FALSE(intersect(Line<double, 2>{{0, 0}, {1, 1}}, Line<double, 2>{{0, 1}, {2, 2}}));
    auto l = intersect(Plane<double>{{0, 0, 1}, 1}, Plane<double>{{1, 0, 0}, 2});
    REQUIRE(l);
    CHECK(l->origin == P3{2, 0, 1});
    CHECK(std::abs(l->direction[1]) == 1.0);
    CHECK_FALSE(intersect(Plane<double>{{0, 0, 1}, 1}, Plane<double>{{0, 0, 1}, 2}));
    CHECK(overlaps(Aabb<double, 2>{{0, 0}, {2, 2}}, Aabb<double, 2>{{1, 1}, {3, 3}}));
    CHECK_FALSE(overlaps(Aabb<double, 2>{{0, 0}, {1, 1}}, Aabb<double, 2>{{2, 2}, {3, 3}}));
    CHECK_FALSE(overlaps(Aabb<double, 2>::empty(), Aabb<double, 2>{{0, 0}, {1, 1}}));
    CHECK(overlaps(Ball<double, 3>{{0, 0, 0}, 1}, Ball<double, 3>{{1.5, 0, 0}, 1}));
    CHECK_FALSE(overlaps(Ball<double, 3>{{0, 0, 0}, 1}, Ball<double, 3>{{2.5, 0, 0}, 1}));
    CHECK(overlaps(Ball<double, 2>{{2, 0.5}, 1.1}, Aabb<double, 2>{{0, 0}, {1, 1}}));
    CHECK(segmentsIntersect(Segment<double, 2>{{0, 0}, {2, 2}}, Segment<double, 2>{{0, 2}, {2, 0}}));
    CHECK(segmentsIntersect(Segment<double, 2>{{0, 0}, {2, 0}}, Segment<double, 2>{{1, 0}, {3, 0}})); // 겹치는 공선
    CHECK(segmentsIntersect(Segment<double, 2>{{0, 0}, {1, 0}}, Segment<double, 2>{{1, 0}, {1, 1}}));  // 끝점 접촉
    CHECK_FALSE(segmentsIntersect(Segment<double, 2>{{0, 0}, {1, 0}}, Segment<double, 2>{{2, 0}, {3, 0}}));
}

TEST_CASE("Measure: areas and volumes") {
    CHECK(area(Triangle<double, 2>{{0, 0}, {4, 0}, {0, 3}}) == 6.0);
    CHECK(signedArea(Triangle<double, 2>{{0, 0}, {0, 3}, {4, 0}}) == -6.0);
    CHECK(area(Triangle<double, 3>{{0, 0, 0}, {4, 0, 0}, {0, 3, 0}}) == 6.0);
    CHECK(area(Circle<double>{{0, 0}, 2}) == doctest::Approx(4 * std::numbers::pi));
    CHECK(circumference(Circle<double>{{0, 0}, 1}) == doctest::Approx(2 * std::numbers::pi));
    CHECK(area(Ellipse<double>{{0, 0}, 2, 3, 0}) == doctest::Approx(6 * std::numbers::pi));
    CHECK(area(Rectangle<double>{{0, 0}, {2, 3}}) == 6.0);
    CHECK(area(Rectangle<double>::empty()) == 0.0);
    CHECK(volume(Sphere<double>{{0, 0, 0}, 3}) == doctest::Approx(36 * std::numbers::pi));
    CHECK(surfaceArea(Sphere<double>{{0, 0, 0}, 1}) == doctest::Approx(4 * std::numbers::pi));
    CHECK(volume(Aabb<double, 3>{{0, 0, 0}, {1, 2, 3}}) == 6.0);
    CHECK(surfaceArea(Aabb<double, 3>{{0, 0, 0}, {1, 2, 3}}) == 22.0);
    CHECK(signedVolume(P3{0, 0, 0}, P3{1, 0, 0}, P3{0, 1, 0}, P3{0, 0, 1}) == doctest::Approx(1.0 / 6.0));
}

TEST_CASE("Measure: barycentric coordinates reconstruct the point") {
    Triangle<double, 2> t{{0, 0}, {4, 0}, {0, 4}};
    auto b = barycentric(t, P2{1, 1});
    REQUIRE(b);
    CHECK((*b)[0] == doctest::Approx(0.5));
    CHECK((*b)[1] == doctest::Approx(0.25));
    CHECK((*b)[2] == doctest::Approx(0.25));
    const P2 back = t.a * (*b)[0] + t.b * (*b)[1] + t.c * (*b)[2];
    CHECK(back[0] == doctest::Approx(1.0));
    CHECK(barycentric(Triangle<double, 2>{{0, 0}, {1, 1}, {2, 2}}, P2{1, 0}).error().code == MathErrorCode::DomainError);
    auto b3 = barycentric(Triangle<double, 3>{{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}, P3{0.2, 0.3, 7});
    CHECK((*b3)[2] == doctest::Approx(0.3));
}

TEST_CASE("Predicates: orientation, in-circle, point in triangle") {
    CHECK(orient2d(P2{0, 0}, P2{1, 0}, P2{0, 1}) > 0.0);
    CHECK(orientation(P2{0, 0}, P2{1, 0}, P2{0, 1}) == Orientation::CounterClockwise);
    CHECK(orientation(P2{0, 0}, P2{0, 1}, P2{1, 0}) == Orientation::Clockwise);
    CHECK(orientation(P2{0, 0}, P2{1, 1}, P2{2, 2}) == Orientation::Collinear);
    CHECK(orient3d(P3{0, 0, 0}, P3{1, 0, 0}, P3{0, 1, 0}, P3{0, 0, 1}) > 0.0);
    CHECK(inCircle(P2{0, 0}, P2{2, 0}, P2{0, 2}, P2{1, 1}) > 0.0);
    CHECK(inCircle(P2{0, 0}, P2{2, 0}, P2{0, 2}, P2{5, 5}) < 0.0);
    Triangle<double, 2> t{{0, 0}, {2, 0}, {0, 2}};
    CHECK(pointInTriangle(t, P2{0.5, 0.5}));
    CHECK(pointInTriangle(t, P2{1, 0}));  // 경계
    CHECK_FALSE(pointInTriangle(t, P2{2, 2}));
    CHECK(pointInTriangle(Triangle<double, 2>{{0, 0}, {0, 2}, {2, 0}}, P2{0.5, 0.5})); // 시계 방향
}

TEST_CASE("Polygon: area, perimeter, centroid, containment, convexity") {
    const std::vector<P2> square{{0, 0}, {2, 0}, {2, 2}, {0, 2}};
    const std::span<const P2> sq(square);
    CHECK(polygonSignedArea(sq) == 4.0);
    CHECK(polygonPerimeter(sq) == 8.0);
    CHECK(*polygonCentroid(sq) == P2{1, 1});
    CHECK(pointInPolygon(sq, P2{1, 1}));
    CHECK_FALSE(pointInPolygon(sq, P2{3, 1}));
    CHECK(isConvex(sq));
    const std::vector<P2> cw{{0, 0}, {0, 2}, {2, 2}, {2, 0}};
    CHECK(polygonSignedArea(std::span<const P2>(cw)) == -4.0);
    CHECK(polygonArea(std::span<const P2>(cw)) == 4.0);
    const std::vector<P2> lshape{{0, 0}, {2, 0}, {2, 1}, {1, 1}, {1, 2}, {0, 2}};
    CHECK(polygonArea(std::span<const P2>(lshape)) == 3.0);
    CHECK_FALSE(isConvex(std::span<const P2>(lshape)));
    CHECK_FALSE(pointInPolygon(std::span<const P2>(lshape), P2{1.5, 1.5}));
    const std::vector<P2> star{{0, 3}, {1, -2}, {-2, 1}, {2, 1}, {-1, -2}}; // 자기 교차 오각별
    CHECK_FALSE(isConvex(std::span<const P2>(star)));
    const std::vector<P2> line{{0, 0}, {1, 1}};
    CHECK(polygonCentroid(std::span<const P2>(line)).error().code == MathErrorCode::InsufficientData);
    const std::vector<P2> flat{{0, 0}, {1, 0}, {2, 0}};
    CHECK(polygonCentroid(std::span<const P2>(flat)).error().code == MathErrorCode::DomainError);
    // 원점에서 먼 다각형도 넓이가 정확하다 (첫 꼭짓점 기준 이동)
    std::vector<P2> far;
    for (const P2& p : square) {
        far.push_back(p + P2{1e9, 1e9});
    }
    CHECK(polygonArea(std::span<const P2>(far)) == 4.0);
    const std::vector<Point2<float>> fsq{{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    CHECK(polygonArea(std::span<const Point2<float>>(fsq)) == 1.0f);
}

TEST_CASE("Coordinates: polar, spherical, cylindrical round trips") {
    auto pc = toPolar(P2{0, 2});
    CHECK(pc.radius == 2.0);
    CHECK(pc.angle == doctest::Approx(std::numbers::pi / 2));
    auto back = fromPolar(pc);
    CHECK(back[0] == doctest::Approx(0.0).epsilon(1e-15));
    CHECK(back[1] == doctest::Approx(2.0));
    const P3 p{1, 2, 3};
    const P3 s = fromSpherical(toSpherical(p));
    const P3 c = fromCylindrical(toCylindrical(p));
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(s[i] == doctest::Approx(p[i]));
        CHECK(c[i] == doctest::Approx(p[i]));
    }
    CHECK(toSpherical(P3{0, 0, 5}).polar == 0.0);
    CHECK(toSpherical(P3{0, 0, 0}).radius == 0.0);
    CHECK(toDegrees(std::numbers::pi) == doctest::Approx(180.0));
    CHECK(toRadians(90.0f) == doctest::Approx(std::numbers::pi_v<float> / 2));
}
