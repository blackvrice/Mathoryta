// LinearAlgebra: Axiontela Vec · Quat · Mat4 상호 운용
#include <doctest/doctest.h>

#include <cmath>

#include <axiontela/math/Mat4.hpp>
#include <axiontela/math/Quat.hpp>
#include <mathoryta/linalg/LinearAlgebra.hpp>

using namespace mathoryta;

TEST_CASE("Interop: vectors round-trip through Axiontela types") {
    const axiontela::Vec2 v2{1.f, 2.f};
    const axiontela::Vec3 v3{1.f, 2.f, 3.f};
    const axiontela::Vec4 v4{1.f, 2.f, 3.f, 4.f};
    CHECK(toAxiontela(toFixed(v2)) == v2);
    CHECK(toAxiontela(toFixed(v3)) == v3);
    CHECK(toAxiontela(toFixed(v4)) == v4);
    const auto d = toFixed<double>(v3);
    static_assert(std::is_same_v<decltype(d), const FixedVector<double, 3>>);
    CHECK(d[2] == 3.0);
    // Axiontela 의 cross 와 Mathoryta 의 cross 가 같은 결과
    const axiontela::Vec3 a{1.f, 2.f, 3.f}, b{-2.f, 0.5f, 4.f};
    CHECK(toAxiontela(cross(toFixed(a), toFixed(b))) == axiontela::cross(a, b));
}

TEST_CASE("Interop: Mat4 column-major ↔ FixedMatrix row-major keeps (row, col) values") {
    const axiontela::Mat4 t = axiontela::Mat4::translation({1.f, 2.f, 3.f}) * axiontela::Mat4::scale({2.f, 2.f, 2.f});
    const FixedMatrix<float, 4, 4> m = toFixed(t);
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            CHECK(m(static_cast<std::size_t>(r), static_cast<std::size_t>(c)) == t.at(r, c));
        }
    }
    CHECK(m(0, 3) == 1.f); // 이동 성분은 마지막 열
    CHECK(toAxiontela(m) == t);
    // 같은 점 변환 결과
    const axiontela::Vec3 p{1.f, 1.f, 1.f};
    const auto mp = m * FixedVector<float, 4>{1.f, 1.f, 1.f, 1.f};
    const axiontela::Vec3 tp = axiontela::transformPoint(t, p);
    CHECK(mp[0] == tp.x);
    CHECK(mp[1] == tp.y);
    CHECK(mp[2] == tp.z);
    // 역행렬: Mathoryta (부분 피벗 LU) 와 Axiontela 가 같은 행렬을 낸다 (반올림 범위)
    auto inv = inverse(toFixed<double>(t));
    auto axInv = axiontela::inverse(t);
    REQUIRE(inv);
    REQUIRE(axInv.has_value());
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            CHECK((*inv)(static_cast<std::size_t>(r), static_cast<std::size_t>(c)) == doctest::Approx(axInv->at(r, c)).epsilon(1e-6));
        }
    }
    CHECK(determinant(toFixed<double>(t)) == doctest::Approx(axiontela::determinant(t)));
}

TEST_CASE("Interop: quaternion rotation matrix matches Axiontela rotate") {
    const float h = std::sqrt(0.5f);
    const axiontela::Quat q{0.f, 0.f, h, h}; // z 축 90°
    const auto r = rotationMatrix(q);
    const axiontela::Vec3 v{1.f, 0.f, 0.f};
    const auto rv = r * toFixed(v);
    const axiontela::Vec3 expected = axiontela::rotate(q, v);
    CHECK(rv[0] == doctest::Approx(expected.x));
    CHECK(rv[1] == doctest::Approx(expected.y));
    CHECK(rv[2] == doctest::Approx(expected.z));
    // 회전 행렬은 직교: RᵀR = I, det = 1
    const auto rtr = transpose(r) * r;
    CHECK(rtr(0, 0) == doctest::Approx(1.f));
    CHECK(rtr(0, 1) == doctest::Approx(0.f));
    CHECK(determinant(r) == doctest::Approx(1.f));
    CHECK(toQuat(toFixed(q)) == q);
    // Axiontela Mat4::rotation 의 왼쪽 위 3x3 과 같다
    const auto m4 = toFixed(axiontela::Mat4::rotation(q));
    for (std::size_t i = 0; i < 3; ++i) {
        for (std::size_t j = 0; j < 3; ++j) {
            CHECK(r(i, j) == m4(i, j));
        }
    }
}
