#pragma once
// 고정 크기 행렬 (LinearAlgebra 모듈). docs/API.md "LinearAlgebra · FixedMatrix".
//
// FixedMatrix<T, Rows, Cols>: 행 우선 (row-major) std::array<T, Rows*Cols> 하나를 가진 집합체. 인라인 저장 · constexpr.
//   - 집합체 초기화는 행 우선 순서: FixedMatrix<double, 2, 2>{1, 2,
//                                                               3, 4}
//   - 차원은 형식에 들어 있으므로 곱셈 · 덧셈의 차원 불일치는 컴파일 오류다.
//   - 행렬식 · 역행렬 · 선형계는 linalg/Elimination.hpp (부분 피벗 가우스 소거).
//   - Axiontela Mat4 (열 우선) 와의 변환: linalg/AxiontelaInterop.hpp.
//
// 곱셈의 누적 순서: C(i,j) = Σ_k A(i,k)·B(k,j) 를 k = 0..K-1 순서로 (결정론).
// 스레드 안전: 값 타입.

#include <array>
#include <cmath>
#include <cstddef>

#include <mathoryta/linalg/FixedVector.hpp>
#include <mathoryta/linalg/MatrixView.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Arithmetic T, std::size_t Rows, std::size_t Cols>
struct FixedMatrix {
    static_assert(Rows > 0 && Cols > 0, "FixedMatrix needs at least one row and column");
    using value_type = T;
    using size_type = std::size_t;

    std::array<T, Rows * Cols> elements{}; // 행 우선

    [[nodiscard]] static constexpr size_type rows() noexcept { return Rows; }
    [[nodiscard]] static constexpr size_type cols() noexcept { return Cols; }
    [[nodiscard]] static constexpr size_type size() noexcept { return Rows * Cols; }

    [[nodiscard]] static constexpr FixedMatrix zero() noexcept { return {}; }
    [[nodiscard]] static constexpr FixedMatrix filled(T value) noexcept {
        FixedMatrix m;
        m.elements.fill(value);
        return m;
    }
    [[nodiscard]] static constexpr FixedMatrix identity() noexcept
        requires(Rows == Cols)
    {
        FixedMatrix m;
        for (size_type i = 0; i < Rows; ++i) {
            m(i, i) = T(1);
        }
        return m;
    }
    [[nodiscard]] static constexpr FixedMatrix diagonal(const FixedVector<T, Rows>& d) noexcept
        requires(Rows == Cols)
    {
        FixedMatrix m;
        for (size_type i = 0; i < Rows; ++i) {
            m(i, i) = d[i];
        }
        return m;
    }
    [[nodiscard]] static constexpr FixedMatrix fromRows(const std::array<FixedVector<T, Cols>, Rows>& r) noexcept {
        FixedMatrix m;
        for (size_type i = 0; i < Rows; ++i) {
            for (size_type j = 0; j < Cols; ++j) {
                m(i, j) = r[i][j];
            }
        }
        return m;
    }
    [[nodiscard]] static constexpr FixedMatrix fromColumns(const std::array<FixedVector<T, Rows>, Cols>& c) noexcept {
        FixedMatrix m;
        for (size_type i = 0; i < Rows; ++i) {
            for (size_type j = 0; j < Cols; ++j) {
                m(i, j) = c[j][i];
            }
        }
        return m;
    }

    [[nodiscard]] constexpr T& operator()(size_type r, size_type c) noexcept { return elements[r * Cols + c]; }
    [[nodiscard]] constexpr const T& operator()(size_type r, size_type c) const noexcept { return elements[r * Cols + c]; }
    [[nodiscard]] constexpr T* data() noexcept { return elements.data(); }
    [[nodiscard]] constexpr const T* data() const noexcept { return elements.data(); }

    [[nodiscard]] constexpr FixedVector<T, Cols> row(size_type r) const noexcept {
        FixedVector<T, Cols> v;
        for (size_type j = 0; j < Cols; ++j) {
            v[j] = (*this)(r, j);
        }
        return v;
    }
    [[nodiscard]] constexpr FixedVector<T, Rows> col(size_type c) const noexcept {
        FixedVector<T, Rows> v;
        for (size_type i = 0; i < Rows; ++i) {
            v[i] = (*this)(i, c);
        }
        return v;
    }
    constexpr void setRow(size_type r, const FixedVector<T, Cols>& v) noexcept {
        for (size_type j = 0; j < Cols; ++j) {
            (*this)(r, j) = v[j];
        }
    }
    constexpr void setCol(size_type c, const FixedVector<T, Rows>& v) noexcept {
        for (size_type i = 0; i < Rows; ++i) {
            (*this)(i, c) = v[i];
        }
    }

    [[nodiscard]] constexpr MatrixView<T> view() noexcept { return MatrixView<T>::rowMajor(elements.data(), Rows, Cols); }
    [[nodiscard]] constexpr MatrixView<const T> view() const noexcept {
        return MatrixView<const T>::rowMajor(elements.data(), Rows, Cols);
    }

    friend constexpr bool operator==(const FixedMatrix&, const FixedMatrix&) noexcept = default;

    constexpr FixedMatrix& operator+=(const FixedMatrix& o) noexcept {
        for (size_type i = 0; i < Rows * Cols; ++i) {
            elements[i] += o.elements[i];
        }
        return *this;
    }
    constexpr FixedMatrix& operator-=(const FixedMatrix& o) noexcept {
        for (size_type i = 0; i < Rows * Cols; ++i) {
            elements[i] -= o.elements[i];
        }
        return *this;
    }
    constexpr FixedMatrix& operator*=(T s) noexcept {
        for (auto& e : elements) {
            e *= s;
        }
        return *this;
    }
    constexpr FixedMatrix& operator/=(T s) noexcept {
        for (auto& e : elements) {
            e /= s;
        }
        return *this;
    }
    [[nodiscard]] friend constexpr FixedMatrix operator+(FixedMatrix a, const FixedMatrix& b) noexcept { return a += b; }
    [[nodiscard]] friend constexpr FixedMatrix operator-(FixedMatrix a, const FixedMatrix& b) noexcept { return a -= b; }
    [[nodiscard]] friend constexpr FixedMatrix operator*(FixedMatrix a, T s) noexcept { return a *= s; }
    [[nodiscard]] friend constexpr FixedMatrix operator*(T s, FixedMatrix a) noexcept { return a *= s; }
    [[nodiscard]] friend constexpr FixedMatrix operator/(FixedMatrix a, T s) noexcept { return a /= s; }
    [[nodiscard]] friend constexpr FixedMatrix operator-(FixedMatrix a) noexcept {
        for (auto& e : a.elements) {
            e = static_cast<T>(-e);
        }
        return a;
    }
};

template <Arithmetic T, std::size_t R, std::size_t K, std::size_t C>
[[nodiscard]] constexpr FixedMatrix<T, R, C> operator*(const FixedMatrix<T, R, K>& a, const FixedMatrix<T, K, C>& b) noexcept {
    FixedMatrix<T, R, C> r;
    for (std::size_t i = 0; i < R; ++i) {
        for (std::size_t j = 0; j < C; ++j) {
            T s = T(0);
            for (std::size_t k = 0; k < K; ++k) {
                s += a(i, k) * b(k, j);
            }
            r(i, j) = s;
        }
    }
    return r;
}

template <Arithmetic T, std::size_t R, std::size_t C>
[[nodiscard]] constexpr FixedVector<T, R> operator*(const FixedMatrix<T, R, C>& m, const FixedVector<T, C>& v) noexcept {
    FixedVector<T, R> r;
    for (std::size_t i = 0; i < R; ++i) {
        T s = T(0);
        for (std::size_t k = 0; k < C; ++k) {
            s += m(i, k) * v[k];
        }
        r[i] = s;
    }
    return r;
}

template <Arithmetic T, std::size_t R, std::size_t C>
[[nodiscard]] constexpr FixedMatrix<T, C, R> transpose(const FixedMatrix<T, R, C>& m) noexcept {
    FixedMatrix<T, C, R> r;
    for (std::size_t i = 0; i < R; ++i) {
        for (std::size_t j = 0; j < C; ++j) {
            r(j, i) = m(i, j);
        }
    }
    return r;
}

template <Arithmetic T, std::size_t N>
[[nodiscard]] constexpr T trace(const FixedMatrix<T, N, N>& m) noexcept {
    T s = T(0);
    for (std::size_t i = 0; i < N; ++i) {
        s += m(i, i);
    }
    return s;
}

// a ⊗ b = a bᵀ
template <Arithmetic T, std::size_t R, std::size_t C>
[[nodiscard]] constexpr FixedMatrix<T, R, C> outer(const FixedVector<T, R>& a, const FixedVector<T, C>& b) noexcept {
    FixedMatrix<T, R, C> r;
    for (std::size_t i = 0; i < R; ++i) {
        for (std::size_t j = 0; j < C; ++j) {
            r(i, j) = a[i] * b[j];
        }
    }
    return r;
}

template <Arithmetic T, std::size_t R, std::size_t C>
[[nodiscard]] constexpr FixedMatrix<T, R, C> hadamard(const FixedMatrix<T, R, C>& a, const FixedMatrix<T, R, C>& b) noexcept {
    FixedMatrix<T, R, C> r;
    for (std::size_t i = 0; i < R * C; ++i) {
        r.elements[i] = a.elements[i] * b.elements[i];
    }
    return r;
}

} // namespace mathoryta
