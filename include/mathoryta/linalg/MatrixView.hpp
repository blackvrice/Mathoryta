#pragma once
// 소유하지 않는 2 차원 보폭 행렬 뷰 (LinearAlgebra 모듈). docs/API.md "LinearAlgebra · 뷰".
//
// MatrixView<T>: 원소 (r, c) = data[r * rowStride + c * colStride].
//   - 행 우선 (row-major): rowStride = cols, colStride = 1  → MatrixView::rowMajor
//   - 열 우선 (column-major): rowStride = 1, colStride = rows → MatrixView::columnMajor
//   - 부분 행렬 (block) · 전치 (transposed) · 행 · 열 · 대각선 뷰는 복사 없이 보폭만 바꾼다.
//   - 외부 SDK 의 버퍼 (BLAS · 그래픽 · 바인딩) 를 복사 없이 넘겨받는 경로다.
//   - std::mdspan 의 layout_stride 와 같은 의미. GCC 14 의 libstdc++ 에 <mdspan> 이 없어 자체 형식을 쓴다 —
//     __cpp_lib_mdspan 이 있으면 toMdspan 으로 변환할 수 있다.
//
// 보폭은 원소 단위이며 0 이상이다. 수명 · 스레드 안전 규칙은 VectorView 와 같다.
//
//   float buf[12];                                                       // 3 x 4 행 우선
//   auto m  = mathoryta::MatrixView<float>::rowMajor(buf, 3, 4);
//   auto mt = m.transposed();                                            // 4 x 3, 복사 없음
//   auto b  = m.block(1, 1, 2, 2);                                       // 오른쪽 아래 2 x 2

#include <cstddef>
#include <type_traits>

#if defined(__has_include)
#if __has_include(<version>)
#include <version>
#endif
#endif
#if defined(__cpp_lib_mdspan)
#include <array>
#include <mdspan>
#endif

#include <mathoryta/linalg/VectorView.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

enum class StorageOrder : u32 {
    RowMajor = 0,
    ColumnMajor = 1,
};

template <class T>
class MatrixView {
public:
    using element_type = T;
    using value_type = std::remove_cv_t<T>;
    using size_type = std::size_t;

    constexpr MatrixView() noexcept = default;
    constexpr MatrixView(T* data, size_type rows, size_type cols, size_type rowStride, size_type colStride) noexcept
        : m_data(data), m_rows(rows), m_cols(cols), m_rowStride(rowStride), m_colStride(colStride) {}

    template <class U>
        requires(std::is_const_v<T> && std::same_as<std::remove_const_t<T>, U>)
    constexpr MatrixView(const MatrixView<U>& other) noexcept // NOLINT(google-explicit-constructor)
        : m_data(other.data()), m_rows(other.rows()), m_cols(other.cols()), m_rowStride(other.rowStride()),
          m_colStride(other.colStride()) {}

    [[nodiscard]] static constexpr MatrixView rowMajor(T* data, size_type rows, size_type cols) noexcept {
        return MatrixView(data, rows, cols, cols, 1);
    }
    [[nodiscard]] static constexpr MatrixView columnMajor(T* data, size_type rows, size_type cols) noexcept {
        return MatrixView(data, rows, cols, 1, rows);
    }
    [[nodiscard]] static constexpr MatrixView withOrder(T* data, size_type rows, size_type cols, StorageOrder order) noexcept {
        return order == StorageOrder::RowMajor ? rowMajor(data, rows, cols) : columnMajor(data, rows, cols);
    }

    [[nodiscard]] constexpr T* data() const noexcept { return m_data; }
    [[nodiscard]] constexpr size_type rows() const noexcept { return m_rows; }
    [[nodiscard]] constexpr size_type cols() const noexcept { return m_cols; }
    [[nodiscard]] constexpr size_type size() const noexcept { return m_rows * m_cols; }
    [[nodiscard]] constexpr size_type rowStride() const noexcept { return m_rowStride; }
    [[nodiscard]] constexpr size_type colStride() const noexcept { return m_colStride; }
    [[nodiscard]] constexpr bool empty() const noexcept { return m_rows == 0 || m_cols == 0; }
    [[nodiscard]] constexpr bool isSquare() const noexcept { return m_rows == m_cols; }
    // 행 우선으로 빈틈없이 연속인가 (가장 빠른 커널 경로)
    [[nodiscard]] constexpr bool isContiguousRowMajor() const noexcept {
        return (m_colStride == 1 || m_cols <= 1) && (m_rowStride == m_cols || m_rows <= 1);
    }

    // 범위 검사 없음. 검사가 필요하면 at().
    [[nodiscard]] constexpr T& operator()(size_type r, size_type c) const noexcept {
        return m_data[r * m_rowStride + c * m_colStride];
    }
    [[nodiscard]] constexpr T& at(size_type r, size_type c) const noexcept {
        MATHORYTA_EXPECTS(r < m_rows && c < m_cols, "MatrixView index out of range");
        return (*this)(r, c);
    }

    [[nodiscard]] constexpr MatrixView transposed() const noexcept {
        return MatrixView(m_data, m_cols, m_rows, m_colStride, m_rowStride);
    }
    // (r0, c0) 에서 시작하는 nr x nc 부분 행렬
    [[nodiscard]] constexpr MatrixView block(size_type r0, size_type c0, size_type nr, size_type nc) const noexcept {
        MATHORYTA_EXPECTS(r0 <= m_rows && nr <= m_rows - r0 && c0 <= m_cols && nc <= m_cols - c0,
                          "MatrixView::block out of range");
        return MatrixView(nr == 0 || nc == 0 ? m_data : m_data + r0 * m_rowStride + c0 * m_colStride, nr, nc,
                          m_rowStride, m_colStride);
    }
    [[nodiscard]] constexpr VectorView<T> row(size_type r) const noexcept {
        MATHORYTA_EXPECTS(r < m_rows, "MatrixView::row out of range");
        return VectorView<T>(m_data + r * m_rowStride, m_cols, m_colStride);
    }
    [[nodiscard]] constexpr VectorView<T> col(size_type c) const noexcept {
        MATHORYTA_EXPECTS(c < m_cols, "MatrixView::col out of range");
        return VectorView<T>(m_data + c * m_colStride, m_rows, m_rowStride);
    }
    [[nodiscard]] constexpr VectorView<T> diagonal() const noexcept {
        const size_type n = m_rows < m_cols ? m_rows : m_cols;
        return VectorView<T>(m_data, n, m_rowStride + m_colStride);
    }

#if defined(__cpp_lib_mdspan)
    // std::mdspan (layout_stride) 으로 변환 — 표준 라이브러리가 <mdspan> 을 제공할 때만
    [[nodiscard]] auto toMdspan() const noexcept {
        using Ext = std::dextents<size_type, 2>;
        using Map = std::layout_stride::mapping<Ext>;
        return std::mdspan<T, Ext, std::layout_stride>(
            m_data, Map(Ext(m_rows, m_cols), std::array<size_type, 2>{m_rowStride, m_colStride}));
    }
#endif

private:
    T* m_data = nullptr;
    size_type m_rows = 0;
    size_type m_cols = 0;
    size_type m_rowStride = 0;
    size_type m_colStride = 1;
};

// 두 행렬 뷰가 같은 메모리를 가리킬 수 있는가 (보수적 — 주소 범위가 겹치면 true)
template <class A, class B>
[[nodiscard]] bool mayAlias(const MatrixView<A>& a, const MatrixView<B>& b) noexcept {
    using V = std::remove_cv_t<A>;
    static_assert(std::same_as<V, std::remove_cv_t<B>>);
    auto last = [](const auto& m) { return (m.rows() - 1) * m.rowStride() + (m.cols() - 1) * m.colStride(); };
    const V *lo1 = nullptr, *hi1 = nullptr, *lo2 = nullptr, *hi2 = nullptr;
    if (!detail::addressRange<V>(a.data(), a.empty() ? 0 : last(a), a.empty(), lo1, hi1) ||
        !detail::addressRange<V>(b.data(), b.empty() ? 0 : last(b), b.empty(), lo2, hi2)) {
        return false;
    }
    return detail::rangesOverlap(lo1, hi1, lo2, hi2);
}

} // namespace mathoryta
