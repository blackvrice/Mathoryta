#pragma once
// 동적 크기 행렬 (LinearAlgebra 모듈). docs/API.md "LinearAlgebra · DynamicMatrix".
//
// DynamicMatrix<T, Alloc = std::allocator<T>>: 행 우선 (row-major) 연속 힙 저장. rows × cols 는 실행 시간에 정한다.
//   - 새 원소는 0. 사용자 정의 할당자 · pmr::DynamicMatrix<T> (std::pmr) 지원.
//   - 연산자 (+ - *) 는 차원이 맞지 않으면 MATHORYTA_EXPECTS 로 중단한다. 검사 결과를 MathResult 로 받으려면
//     linalg/Operations.hpp 의 add · subtract · multiply 를 쓴다.
//   - 곱셈은 캐시 블록 커널 (Operations.hpp multiplyInto) — 누적 순서는 k = 0..K-1 고정.
//   - view() 는 MatrixView (복사 없음). 열 우선 데이터는 MatrixView::columnMajor 로 감싸 fromView 로 복사한다.
//
// 스레드 안전: std::vector 와 같다.
//
//   mathoryta::DynamicMatrix<double> a(3, 3);              // 0
//   auto i = mathoryta::DynamicMatrix<double>::identity(3);
//   auto c = a * i + a;                                    // 차원 불일치는 중단
//   auto r = mathoryta::multiply(a, i);                    // MathResult<DynamicMatrix<double>>

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <memory_resource>
#include <utility>
#include <vector>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/linalg/DynamicVector.hpp>
#include <mathoryta/linalg/MatrixView.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Arithmetic T, class Alloc = std::allocator<T>>
class DynamicMatrix {
public:
    using value_type = T;
    using size_type = std::size_t;
    using allocator_type = Alloc;

    DynamicMatrix() = default;
    explicit DynamicMatrix(const Alloc& alloc) : m_data(alloc) {}
    DynamicMatrix(size_type rows, size_type cols, const Alloc& alloc = Alloc())
        : m_rows(rows), m_cols(cols), m_data(checkedSize(rows, cols), T(0), alloc) {}
    DynamicMatrix(size_type rows, size_type cols, T value, const Alloc& alloc = Alloc())
        : m_rows(rows), m_cols(cols), m_data(checkedSize(rows, cols), value, alloc) {}
    // 행 우선 값 목록. 개수가 rows*cols 가 아니면 중단.
    DynamicMatrix(size_type rows, size_type cols, std::initializer_list<T> rowMajor, const Alloc& alloc = Alloc())
        : m_rows(rows), m_cols(cols), m_data(rowMajor, alloc) {
        MATHORYTA_EXPECTS(m_data.size() == checkedSize(rows, cols), "DynamicMatrix initializer size mismatch");
    }

    [[nodiscard]] static DynamicMatrix identity(size_type n, const Alloc& alloc = Alloc()) {
        DynamicMatrix m(n, n, alloc);
        for (size_type i = 0; i < n; ++i) {
            m(i, i) = T(1);
        }
        return m;
    }
    [[nodiscard]] static DynamicMatrix zero(size_type rows, size_type cols, const Alloc& alloc = Alloc()) {
        return DynamicMatrix(rows, cols, alloc);
    }
    // 아무 저장 순서 · 보폭의 뷰를 행 우선으로 복사
    [[nodiscard]] static DynamicMatrix fromView(MatrixView<const T> v, const Alloc& alloc = Alloc()) {
        DynamicMatrix m(v.rows(), v.cols(), alloc);
        for (size_type i = 0; i < v.rows(); ++i) {
            for (size_type j = 0; j < v.cols(); ++j) {
                m(i, j) = v(i, j);
            }
        }
        return m;
    }

    [[nodiscard]] size_type rows() const noexcept { return m_rows; }
    [[nodiscard]] size_type cols() const noexcept { return m_cols; }
    [[nodiscard]] size_type size() const noexcept { return m_data.size(); }
    [[nodiscard]] bool empty() const noexcept { return m_data.empty(); }
    [[nodiscard]] bool isSquare() const noexcept { return m_rows == m_cols; }
    [[nodiscard]] T* data() noexcept { return m_data.data(); }
    [[nodiscard]] const T* data() const noexcept { return m_data.data(); }
    [[nodiscard]] allocator_type get_allocator() const noexcept { return m_data.get_allocator(); }

    [[nodiscard]] T& operator()(size_type r, size_type c) noexcept { return m_data[r * m_cols + c]; }
    [[nodiscard]] const T& operator()(size_type r, size_type c) const noexcept { return m_data[r * m_cols + c]; }
    [[nodiscard]] T& at(size_type r, size_type c) noexcept {
        MATHORYTA_EXPECTS(r < m_rows && c < m_cols, "DynamicMatrix index out of range");
        return m_data[r * m_cols + c];
    }
    [[nodiscard]] const T& at(size_type r, size_type c) const noexcept {
        MATHORYTA_EXPECTS(r < m_rows && c < m_cols, "DynamicMatrix index out of range");
        return m_data[r * m_cols + c];
    }

    [[nodiscard]] MatrixView<T> view() noexcept { return MatrixView<T>::rowMajor(m_data.data(), m_rows, m_cols); }
    [[nodiscard]] MatrixView<const T> view() const noexcept {
        return MatrixView<const T>::rowMajor(m_data.data(), m_rows, m_cols);
    }
    [[nodiscard]] VectorView<T> row(size_type r) noexcept { return view().row(r); }
    [[nodiscard]] VectorView<const T> row(size_type r) const noexcept { return view().row(r); }
    [[nodiscard]] VectorView<T> col(size_type c) noexcept { return view().col(c); }
    [[nodiscard]] VectorView<const T> col(size_type c) const noexcept { return view().col(c); }

    // 크기를 바꾸고 모든 원소를 0 으로 (기존 값은 버린다). 기존 뷰는 무효가 된다.
    void resize(size_type rows, size_type cols) {
        m_data.assign(checkedSize(rows, cols), T(0));
        m_rows = rows;
        m_cols = cols;
    }
    void fill(T value) noexcept { std::fill(m_data.begin(), m_data.end(), value); }

    friend bool operator==(const DynamicMatrix& a, const DynamicMatrix& b) noexcept {
        return a.m_rows == b.m_rows && a.m_cols == b.m_cols && a.m_data == b.m_data;
    }

    DynamicMatrix& operator+=(const DynamicMatrix& o) noexcept {
        MATHORYTA_EXPECTS(m_rows == o.m_rows && m_cols == o.m_cols, "DynamicMatrix += dimension mismatch");
        for (size_type i = 0; i < m_data.size(); ++i) {
            m_data[i] += o.m_data[i];
        }
        return *this;
    }
    DynamicMatrix& operator-=(const DynamicMatrix& o) noexcept {
        MATHORYTA_EXPECTS(m_rows == o.m_rows && m_cols == o.m_cols, "DynamicMatrix -= dimension mismatch");
        for (size_type i = 0; i < m_data.size(); ++i) {
            m_data[i] -= o.m_data[i];
        }
        return *this;
    }
    DynamicMatrix& operator*=(T s) noexcept {
        for (auto& e : m_data) {
            e *= s;
        }
        return *this;
    }
    DynamicMatrix& operator/=(T s) noexcept {
        for (auto& e : m_data) {
            e /= s;
        }
        return *this;
    }
    [[nodiscard]] friend DynamicMatrix operator+(DynamicMatrix a, const DynamicMatrix& b) { return std::move(a += b); }
    [[nodiscard]] friend DynamicMatrix operator-(DynamicMatrix a, const DynamicMatrix& b) { return std::move(a -= b); }
    [[nodiscard]] friend DynamicMatrix operator*(DynamicMatrix a, T s) { return std::move(a *= s); }
    [[nodiscard]] friend DynamicMatrix operator*(T s, DynamicMatrix a) { return std::move(a *= s); }
    [[nodiscard]] friend DynamicMatrix operator/(DynamicMatrix a, T s) { return std::move(a /= s); }
    [[nodiscard]] friend DynamicMatrix operator-(DynamicMatrix a) {
        for (auto& e : a.m_data) {
            e = static_cast<T>(-e);
        }
        return a;
    }

private:
    static size_type checkedSize(size_type rows, size_type cols) noexcept {
        MATHORYTA_EXPECTS(cols == 0 || rows <= static_cast<size_type>(-1) / cols, "DynamicMatrix size overflows size_t");
        return rows * cols;
    }

    size_type m_rows = 0;
    size_type m_cols = 0;
    std::vector<T, Alloc> m_data;
};

namespace pmr {
template <Arithmetic T>
using DynamicMatrix = mathoryta::DynamicMatrix<T, std::pmr::polymorphic_allocator<T>>;
} // namespace pmr

} // namespace mathoryta
