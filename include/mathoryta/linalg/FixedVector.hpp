#pragma once
// 고정 크기 벡터 (LinearAlgebra 모듈). docs/API.md "LinearAlgebra · FixedVector".
//
// FixedVector<T, N>: std::array<T, N> 하나를 가진 집합체 (aggregate). 인라인 저장 · 할당 없음 · constexpr.
//   - 원소 단위 산술 (+ - 스칼라 * /) · dot · hadamard 는 정수도 지원한다.
//   - 노름 · 정규화 · 각도 · 투영은 Real 만.
//   - norm() 은 sqrt(dot(v, v)) — 빠르지만 |원소| > sqrt(max) 면 넘친다. 넘침이 걱정되면 stableNorm().
//   - Axiontela Vec2 · Vec3 · Vec4 와의 변환: linalg/AxiontelaInterop.hpp.
//
// 스레드 안전: 값 타입.
//
//   using V3 = mathoryta::FixedVector<double, 3>;
//   constexpr V3 a{1.0, 0.0, 0.0}, b{0.0, 1.0, 0.0};
//   static_assert(mathoryta::cross(a, b) == V3{0.0, 0.0, 1.0});
//   auto n = mathoryta::normalize(V3{3.0, 4.0, 0.0});   // MathResult — 영벡터면 DivisionByZero

#include <array>
#include <cmath>
#include <cstddef>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/linalg/VectorView.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Arithmetic T, std::size_t N>
struct FixedVector {
    static_assert(N > 0, "FixedVector needs at least one element");
    using value_type = T;
    using size_type = std::size_t;

    std::array<T, N> elements{};

    [[nodiscard]] static constexpr size_type size() noexcept { return N; }
    [[nodiscard]] static constexpr FixedVector zero() noexcept { return {}; }
    [[nodiscard]] static constexpr FixedVector filled(T value) noexcept {
        FixedVector v;
        v.elements.fill(value);
        return v;
    }
    // i 번째 기저 벡터
    [[nodiscard]] static constexpr FixedVector unit(size_type i) noexcept {
        FixedVector v;
        v.elements[i] = T(1);
        return v;
    }

    [[nodiscard]] constexpr T& operator[](size_type i) noexcept { return elements[i]; }
    [[nodiscard]] constexpr const T& operator[](size_type i) const noexcept { return elements[i]; }
    [[nodiscard]] constexpr T* data() noexcept { return elements.data(); }
    [[nodiscard]] constexpr const T* data() const noexcept { return elements.data(); }
    [[nodiscard]] constexpr auto begin() noexcept { return elements.begin(); }
    [[nodiscard]] constexpr auto end() noexcept { return elements.end(); }
    [[nodiscard]] constexpr auto begin() const noexcept { return elements.begin(); }
    [[nodiscard]] constexpr auto end() const noexcept { return elements.end(); }

    [[nodiscard]] constexpr T& x() noexcept { return elements[0]; }
    [[nodiscard]] constexpr T x() const noexcept { return elements[0]; }
    [[nodiscard]] constexpr T& y() noexcept requires(N >= 2) { return elements[1]; }
    [[nodiscard]] constexpr T y() const noexcept requires(N >= 2) { return elements[1]; }
    [[nodiscard]] constexpr T& z() noexcept requires(N >= 3) { return elements[2]; }
    [[nodiscard]] constexpr T z() const noexcept requires(N >= 3) { return elements[2]; }
    [[nodiscard]] constexpr T& w() noexcept requires(N >= 4) { return elements[3]; }
    [[nodiscard]] constexpr T w() const noexcept requires(N >= 4) { return elements[3]; }

    [[nodiscard]] constexpr VectorView<T> view() noexcept { return VectorView<T>(elements.data(), N); }
    [[nodiscard]] constexpr VectorView<const T> view() const noexcept { return VectorView<const T>(elements.data(), N); }

    friend constexpr bool operator==(const FixedVector&, const FixedVector&) noexcept = default;

    constexpr FixedVector& operator+=(const FixedVector& o) noexcept {
        for (size_type i = 0; i < N; ++i) {
            elements[i] += o.elements[i];
        }
        return *this;
    }
    constexpr FixedVector& operator-=(const FixedVector& o) noexcept {
        for (size_type i = 0; i < N; ++i) {
            elements[i] -= o.elements[i];
        }
        return *this;
    }
    constexpr FixedVector& operator*=(T s) noexcept {
        for (auto& e : elements) {
            e *= s;
        }
        return *this;
    }
    // 정수 나눗셈은 0 방향 버림 (C++ 규칙). 0 으로 나누는 것은 호출자 책임 (실수: Inf/NaN, 정수: 정의되지 않음).
    constexpr FixedVector& operator/=(T s) noexcept {
        for (auto& e : elements) {
            e /= s;
        }
        return *this;
    }

    [[nodiscard]] friend constexpr FixedVector operator+(FixedVector a, const FixedVector& b) noexcept { return a += b; }
    [[nodiscard]] friend constexpr FixedVector operator-(FixedVector a, const FixedVector& b) noexcept { return a -= b; }
    [[nodiscard]] friend constexpr FixedVector operator*(FixedVector a, T s) noexcept { return a *= s; }
    [[nodiscard]] friend constexpr FixedVector operator*(T s, FixedVector a) noexcept { return a *= s; }
    [[nodiscard]] friend constexpr FixedVector operator/(FixedVector a, T s) noexcept { return a /= s; }
    [[nodiscard]] friend constexpr FixedVector operator-(FixedVector a) noexcept {
        for (auto& e : a.elements) {
            e = static_cast<T>(-e);
        }
        return a;
    }
};

// --- 원소 단위 · 내적 ----------------------------------------------------------

// 0..N-1 순서로 누적 (결정론)
template <Arithmetic T, std::size_t N>
[[nodiscard]] constexpr T dot(const FixedVector<T, N>& a, const FixedVector<T, N>& b) noexcept {
    T s = T(0);
    for (std::size_t i = 0; i < N; ++i) {
        s += a[i] * b[i];
    }
    return s;
}

template <Arithmetic T>
[[nodiscard]] constexpr FixedVector<T, 3> cross(const FixedVector<T, 3>& a, const FixedVector<T, 3>& b) noexcept {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

// 2 차원 외적의 z 성분 (부호 있는 평행사변형 넓이)
template <Arithmetic T>
[[nodiscard]] constexpr T cross(const FixedVector<T, 2>& a, const FixedVector<T, 2>& b) noexcept {
    return a[0] * b[1] - a[1] * b[0];
}

template <Arithmetic T, std::size_t N>
[[nodiscard]] constexpr FixedVector<T, N> hadamard(const FixedVector<T, N>& a, const FixedVector<T, N>& b) noexcept {
    FixedVector<T, N> r;
    for (std::size_t i = 0; i < N; ++i) {
        r[i] = a[i] * b[i];
    }
    return r;
}

template <Arithmetic T, std::size_t N>
[[nodiscard]] constexpr FixedVector<T, N> elementwiseDivide(const FixedVector<T, N>& a, const FixedVector<T, N>& b) noexcept {
    FixedVector<T, N> r;
    for (std::size_t i = 0; i < N; ++i) {
        r[i] = a[i] / b[i];
    }
    return r;
}

template <Arithmetic T, std::size_t N>
[[nodiscard]] constexpr FixedVector<T, N> elementwiseMin(const FixedVector<T, N>& a, const FixedVector<T, N>& b) noexcept {
    FixedVector<T, N> r;
    for (std::size_t i = 0; i < N; ++i) {
        r[i] = b[i] < a[i] ? b[i] : a[i];
    }
    return r;
}

template <Arithmetic T, std::size_t N>
[[nodiscard]] constexpr FixedVector<T, N> elementwiseMax(const FixedVector<T, N>& a, const FixedVector<T, N>& b) noexcept {
    FixedVector<T, N> r;
    for (std::size_t i = 0; i < N; ++i) {
        r[i] = a[i] < b[i] ? b[i] : a[i];
    }
    return r;
}

// f(원소) 를 적용한 새 벡터
template <Arithmetic T, std::size_t N, class F>
[[nodiscard]] constexpr auto map(const FixedVector<T, N>& v, F&& f) noexcept(noexcept(f(v[0]))) {
    using R = decltype(f(v[0]));
    FixedVector<R, N> r;
    for (std::size_t i = 0; i < N; ++i) {
        r[i] = f(v[i]);
    }
    return r;
}

template <Arithmetic T, std::size_t N>
[[nodiscard]] constexpr T normSquared(const FixedVector<T, N>& v) noexcept {
    return dot(v, v);
}

// --- 실수 전용 -------------------------------------------------------------------

template <Real T, std::size_t N>
[[nodiscard]] T norm(const FixedVector<T, N>& v) noexcept {
    return std::sqrt(dot(v, v));
}

// 넘침 · 언더플로에 안전한 L2 노름 (최대 절댓값으로 나눈 뒤 제곱합)
template <Real T, std::size_t N>
[[nodiscard]] T stableNorm(const FixedVector<T, N>& v) noexcept {
    T scale = T(0);
    for (std::size_t i = 0; i < N; ++i) {
        const T a = std::abs(v[i]);
        if (std::isnan(a)) {
            return a;
        }
        scale = a > scale ? a : scale;
    }
    if (scale == T(0) || std::isinf(scale)) {
        return scale;
    }
    T s = T(0);
    for (std::size_t i = 0; i < N; ++i) {
        const T q = v[i] / scale;
        s += q * q;
    }
    return scale * std::sqrt(s);
}

template <Real T, std::size_t N>
[[nodiscard]] T norm1(const FixedVector<T, N>& v) noexcept {
    T s = T(0);
    for (std::size_t i = 0; i < N; ++i) {
        s += std::abs(v[i]);
    }
    return s;
}

template <Real T, std::size_t N>
[[nodiscard]] T normInf(const FixedVector<T, N>& v) noexcept {
    T m = T(0);
    for (std::size_t i = 0; i < N; ++i) {
        const T a = std::abs(v[i]);
        if (!(a <= m)) { // NaN 전파
            m = a;
        }
    }
    return m;
}

template <Real T, std::size_t N>
[[nodiscard]] T distance(const FixedVector<T, N>& a, const FixedVector<T, N>& b) noexcept {
    return norm(a - b);
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr T distanceSquared(const FixedVector<T, N>& a, const FixedVector<T, N>& b) noexcept {
    return normSquared(a - b);
}

// 단위 벡터. 길이가 0 (또는 NaN) 이면 DivisionByZero · NonFiniteInput.
template <Real T, std::size_t N>
[[nodiscard]] MathResult<FixedVector<T, N>> normalize(const FixedVector<T, N>& v) noexcept {
    const T len = stableNorm(v);
    if (std::isnan(len) || std::isinf(len)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "normalize: non-finite length");
    }
    if (len == T(0)) {
        return makeMathError(MathErrorCode::DivisionByZero, "normalize: zero-length vector");
    }
    return v / len;
}

template <Real T, std::size_t N>
[[nodiscard]] constexpr FixedVector<T, N> lerp(const FixedVector<T, N>& a, const FixedVector<T, N>& b, T t) noexcept {
    return a + (b - a) * t;
}

// v 를 onto 방향으로 투영. onto 가 영벡터면 DivisionByZero.
template <Real T, std::size_t N>
[[nodiscard]] MathResult<FixedVector<T, N>> project(const FixedVector<T, N>& v, const FixedVector<T, N>& onto) noexcept {
    const T d = dot(onto, onto);
    if (d == T(0)) {
        return makeMathError(MathErrorCode::DivisionByZero, "project: zero-length target");
    }
    return onto * (dot(v, onto) / d);
}

// 두 벡터 사이의 각 [0, π] (라디안). Kahan 의 공식 2·atan2(‖a‖b − ‖b‖a‖, ‖a‖b + ‖b‖a‖) — acos 보다
// 0 · π 근처에서 정확하다. 둘 중 하나가 영벡터면 DivisionByZero.
template <Real T, std::size_t N>
[[nodiscard]] MathResult<T> angle(const FixedVector<T, N>& a, const FixedVector<T, N>& b) noexcept {
    const T na = stableNorm(a);
    const T nb = stableNorm(b);
    if (na == T(0) || nb == T(0)) {
        return makeMathError(MathErrorCode::DivisionByZero, "angle: zero-length vector");
    }
    const FixedVector<T, N> u = a * nb;
    const FixedVector<T, N> w = b * na;
    return T(2) * std::atan2(stableNorm(u - w), stableNorm(u + w));
}

} // namespace mathoryta
