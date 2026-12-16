#pragma once
// Axiontela 수학 형식과의 변환 (LinearAlgebra 모듈 — Axiontela::Math 에 의존).
//
// Axiontela 의 Vec2 · Vec3 · Vec4 · Quat · Mat4 (float) 는 게임 · 그래픽 경로의 기본 형식으로 그대로 둔다 —
// Mathoryta 는 이를 대체하지 않는다. 일반 차원 · double · 분해 · 통계가 필요할 때만 변환한다.
//
//   toFixed(Vec2/Vec3/Vec4)  → FixedVector<T, 2/3/4>       (기본 T = float, toFixed<double>(v) 로 넓힐 수 있다)
//   toFixed(Quat)            → FixedVector<T, 4> (x, y, z, w)
//   toFixed(Mat4)            → FixedMatrix<T, 4, 4>         ★ 저장 순서 변환: Mat4 는 열 우선 (columns[c].row),
//                                                            FixedMatrix 는 행 우선. 원소 (r, c) 의 값은 같다.
//   toAxiontela(FixedVector<float, 2/3/4>) → Vec2/Vec3/Vec4
//   toAxiontela(FixedMatrix<float, 4, 4>)  → Mat4
//   toQuat(FixedVector<float, 4>)          → Quat
//   rotationMatrix(Quat)                   → FixedMatrix<T, 3, 3> (단위 쿼터니언 가정 — Axiontela Mat4::rotation 과 같은 식)
//
// 비용: 값 복사 (최대 16 개 float). Mat4 를 복사 없이 MatrixView 로 보는 것은 하지 않는다 — Mat4 의 Vec4 멤버를
// 하나의 float 배열처럼 포인터 산술로 읽는 것은 C++ 객체 모델상 정의되지 않은 동작이다.
// 정밀도: float → double 변환은 정확하다. double → float (toAxiontela 에 double 을 넣으려면 먼저 변환) 은 반올림된다.
//
// 스레드 안전: 순수 함수.

#include <axiontela/math/Mat4.hpp>
#include <axiontela/math/Quat.hpp>
#include <axiontela/math/Vec2.hpp>
#include <axiontela/math/Vec3.hpp>
#include <mathoryta/linalg/FixedMatrix.hpp>
#include <mathoryta/linalg/FixedVector.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Real T = float>
[[nodiscard]] constexpr FixedVector<T, 2> toFixed(const axiontela::Vec2& v) noexcept {
    return {static_cast<T>(v.x), static_cast<T>(v.y)};
}
template <Real T = float>
[[nodiscard]] constexpr FixedVector<T, 3> toFixed(const axiontela::Vec3& v) noexcept {
    return {static_cast<T>(v.x), static_cast<T>(v.y), static_cast<T>(v.z)};
}
template <Real T = float>
[[nodiscard]] constexpr FixedVector<T, 4> toFixed(const axiontela::Vec4& v) noexcept {
    return {static_cast<T>(v.x), static_cast<T>(v.y), static_cast<T>(v.z), static_cast<T>(v.w)};
}
template <Real T = float>
[[nodiscard]] constexpr FixedVector<T, 4> toFixed(const axiontela::Quat& q) noexcept {
    return {static_cast<T>(q.x), static_cast<T>(q.y), static_cast<T>(q.z), static_cast<T>(q.w)};
}
template <Real T = float>
[[nodiscard]] constexpr FixedMatrix<T, 4, 4> toFixed(const axiontela::Mat4& m) noexcept {
    FixedMatrix<T, 4, 4> r;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            r(static_cast<std::size_t>(row), static_cast<std::size_t>(col)) = static_cast<T>(m.at(row, col));
        }
    }
    return r;
}

[[nodiscard]] constexpr axiontela::Vec2 toAxiontela(const FixedVector<float, 2>& v) noexcept {
    return {v[0], v[1]};
}
[[nodiscard]] constexpr axiontela::Vec3 toAxiontela(const FixedVector<float, 3>& v) noexcept {
    return {v[0], v[1], v[2]};
}
[[nodiscard]] constexpr axiontela::Vec4 toAxiontela(const FixedVector<float, 4>& v) noexcept {
    return {v[0], v[1], v[2], v[3]};
}
[[nodiscard]] constexpr axiontela::Mat4 toAxiontela(const FixedMatrix<float, 4, 4>& m) noexcept {
    axiontela::Mat4 r;
    for (std::size_t col = 0; col < 4; ++col) {
        r.columns[col] = axiontela::Vec4{m(0, col), m(1, col), m(2, col), m(3, col)};
    }
    return r;
}
[[nodiscard]] constexpr axiontela::Quat toQuat(const FixedVector<float, 4>& v) noexcept {
    return {v[0], v[1], v[2], v[3]};
}

template <Real T = float>
[[nodiscard]] constexpr FixedMatrix<T, 3, 3> rotationMatrix(const axiontela::Quat& q) noexcept {
    const T x = static_cast<T>(q.x), y = static_cast<T>(q.y), z = static_cast<T>(q.z), w = static_cast<T>(q.w);
    const T xx = x * x, yy = y * y, zz = z * z;
    const T xy = x * y, xz = x * z, yz = y * z;
    const T wx = w * x, wy = w * y, wz = w * z;
    return FixedMatrix<T, 3, 3>{T(1) - T(2) * (yy + zz), T(2) * (xy - wz),        T(2) * (xz + wy),
                                T(2) * (xy + wz),        T(1) - T(2) * (xx + zz), T(2) * (yz - wx),
                                T(2) * (xz - wy),        T(2) * (yz + wx),        T(1) - T(2) * (xx + yy)};
}

} // namespace mathoryta
