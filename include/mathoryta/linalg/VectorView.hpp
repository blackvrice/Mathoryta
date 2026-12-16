#pragma once
// 소유하지 않는 보폭 (stride) 벡터 뷰 (LinearAlgebra 모듈). docs/API.md "LinearAlgebra · 뷰".
//
// VectorView<T>        data[i * stride], i < size. T 가 const 면 읽기 전용.
//   - 복사 없이 외부 버퍼 · 행렬의 행 · 열 · 대각선을 가리킨다.
//   - 보폭은 원소 단위이며 0 이상이다 (stride 0 = 같은 원소를 반복 — 읽기 전용 브로드캐스트에만 쓴다).
//   - VectorView<T> → VectorView<const T> 는 암시적 변환.
//
// 수명: 뷰는 원본보다 오래 살면 안 된다 (std::span 과 같다). 원본의 크기를 바꾸면 (DynamicVector::resize) 무효.
// 스레드 안전: 뷰 자체는 값 타입. 같은 원소를 여러 스레드가 쓰면 호출자가 동기화한다.
//
//   std::vector<double> buf(30);
//   auto every3rd = mathoryta::VectorView<double>(buf.data(), 10, 3);   // buf[0], buf[3], ..., buf[27]

#include <cstddef>
#include <functional>
#include <iterator>
#include <span>
#include <type_traits>

#include <mathoryta/base/MathError.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <class T>
class VectorView {
public:
    using element_type = T;
    using value_type = std::remove_cv_t<T>;
    using size_type = std::size_t;

    constexpr VectorView() noexcept = default;
    constexpr VectorView(T* data, size_type size, size_type stride = 1) noexcept
        : m_data(data), m_size(size), m_stride(stride) {}
    // 연속 메모리
    constexpr VectorView(std::span<T> s) noexcept : m_data(s.data()), m_size(s.size()), m_stride(1) {} // NOLINT

    // VectorView<T> → VectorView<const T>
    template <class U>
        requires(std::is_const_v<T> && std::same_as<std::remove_const_t<T>, U>)
    constexpr VectorView(const VectorView<U>& other) noexcept // NOLINT(google-explicit-constructor)
        : m_data(other.data()), m_size(other.size()), m_stride(other.stride()) {}

    [[nodiscard]] constexpr T* data() const noexcept { return m_data; }
    [[nodiscard]] constexpr size_type size() const noexcept { return m_size; }
    [[nodiscard]] constexpr size_type stride() const noexcept { return m_stride; }
    [[nodiscard]] constexpr bool empty() const noexcept { return m_size == 0; }
    [[nodiscard]] constexpr bool isContiguous() const noexcept { return m_stride == 1 || m_size <= 1; }

    // 범위 검사 없음 (뜨거운 경로). 검사가 필요하면 at().
    [[nodiscard]] constexpr T& operator[](size_type i) const noexcept { return m_data[i * m_stride]; }
    [[nodiscard]] constexpr T& at(size_type i) const noexcept {
        MATHORYTA_EXPECTS(i < m_size, "VectorView index out of range");
        return m_data[i * m_stride];
    }

    // 연속일 때만 span 으로 (아니면 전제 조건 실패)
    [[nodiscard]] constexpr std::span<T> span() const noexcept {
        MATHORYTA_EXPECTS(isContiguous(), "VectorView::span requires stride 1");
        return std::span<T>(m_data, m_size);
    }

    // [first, first + count)
    [[nodiscard]] constexpr VectorView subview(size_type first, size_type count) const noexcept {
        MATHORYTA_EXPECTS(first <= m_size && count <= m_size - first, "VectorView::subview out of range");
        return VectorView(m_data + first * m_stride, count, m_stride);
    }

private:
    T* m_data = nullptr;
    size_type m_size = 0;
    size_type m_stride = 1;
};

template <class T>
VectorView(T*, std::size_t) -> VectorView<T>;
template <class T>
VectorView(T*, std::size_t, std::size_t) -> VectorView<T>;

namespace detail {
// 뷰가 덮는 주소 범위 [lo, hi] (원소 포인터). 빈 뷰는 겹치지 않는다.
template <class T>
constexpr bool addressRange(const T* data, std::size_t lastOffset, bool empty, const T*& lo, const T*& hi) noexcept {
    if (empty || data == nullptr) {
        return false;
    }
    lo = data;
    hi = data + lastOffset;
    return true;
}
// 두 주소 범위가 겹치는가 (보수적: 범위가 겹치면 원소가 실제로 겹치지 않아도 true)
template <class T>
bool rangesOverlap(const T* lo1, const T* hi1, const T* lo2, const T* hi2) noexcept {
    std::less_equal<const T*> le;
    return le(lo1, hi2) && le(lo2, hi1);
}
} // namespace detail

// 두 벡터 뷰가 같은 메모리를 가리킬 수 있는가 (보수적)
template <class A, class B>
[[nodiscard]] bool mayAlias(const VectorView<A>& a, const VectorView<B>& b) noexcept {
    using V = std::remove_cv_t<A>;
    static_assert(std::same_as<V, std::remove_cv_t<B>>);
    const V *lo1 = nullptr, *hi1 = nullptr, *lo2 = nullptr, *hi2 = nullptr;
    if (!detail::addressRange<V>(a.data(), a.empty() ? 0 : (a.size() - 1) * a.stride(), a.empty(), lo1, hi1) ||
        !detail::addressRange<V>(b.data(), b.empty() ? 0 : (b.size() - 1) * b.stride(), b.empty(), lo2, hi2)) {
        return false;
    }
    return detail::rangesOverlap(lo1, hi1, lo2, hi2);
}

} // namespace mathoryta
