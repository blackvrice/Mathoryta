#pragma once
// 정밀도 정책에 따른 합 · 내적 (Base 모듈). 선형대수 · 통계가 같은 누적 규칙을 공유한다.
//
//   NeumaierSum<T>                      보상 합 누적기 (Kahan–Babuška–Neumaier)
//   sum(span, policy)                   연속 메모리의 합
//   sumIndexed(n, get, policy)          get(i) 로 읽는 합 (보폭 · 뷰)
//   dotIndexed(n, getA, getB, policy)   내적
//
// 연산 순서 (결정론 계약):
//   Fast      i = 0..n-1 순서로 누적
//   Balanced  블록 (kPairwiseBlock = 128 개) 은 순서대로, 블록 사이는 앞쪽 절반 · 뒤쪽 절반의 재귀 합
//   Accurate  i = 0..n-1 순서로 Neumaier 누적
// NaN · Inf 는 IEEE 규칙대로 전파한다 (Accurate 는 Inf 가 있으면 결과가 Inf 또는 NaN 이 될 수 있다 — Inf - Inf).
//
// 정수 형식: Fast 만 의미가 있다 (모든 정책이 같은 결과). 넘침은 호출자 책임.
// 스레드 안전: 순수 함수.

#include <cmath>
#include <cstddef>
#include <span>

#include <mathoryta/base/Base.hpp>
#include <mathoryta/base/Policy.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Real T>
class NeumaierSum {
public:
    constexpr NeumaierSum() noexcept = default;
    constexpr explicit NeumaierSum(T initial) noexcept : m_sum(initial) {}

    constexpr void add(T x) noexcept {
        const T t = m_sum + x;
        if (std::abs(m_sum) >= std::abs(x)) {
            m_compensation += (m_sum - t) + x;
        } else {
            m_compensation += (x - t) + m_sum;
        }
        m_sum = t;
    }
    [[nodiscard]] constexpr T value() const noexcept { return m_sum + m_compensation; }

private:
    T m_sum = T(0);
    T m_compensation = T(0);
};

inline constexpr std::size_t kPairwiseBlock = 128;

namespace detail {
template <class T, class Get>
constexpr T pairwiseSum(std::size_t first, std::size_t count, const Get& get) noexcept {
    if (count <= kPairwiseBlock) {
        T s = T(0);
        for (std::size_t i = 0; i < count; ++i) {
            s += get(first + i);
        }
        return s;
    }
    // 블록 경계에서 나눈다 (앞쪽 절반이 블록의 배수) — 순서가 n 에만 의존한다
    const std::size_t blocks = (count + kPairwiseBlock - 1) / kPairwiseBlock;
    const std::size_t half = (blocks / 2) * kPairwiseBlock;
    return pairwiseSum<T>(first, half, get) + pairwiseSum<T>(first + half, count - half, get);
}
} // namespace detail

template <Arithmetic T, class Get>
[[nodiscard]] constexpr T sumIndexed(std::size_t n, const Get& get, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    if constexpr (Real<T>) {
        if (policy == PrecisionPolicy::Balanced) {
            return detail::pairwiseSum<T>(0, n, get);
        }
        if (policy == PrecisionPolicy::Accurate) {
            NeumaierSum<T> acc;
            for (std::size_t i = 0; i < n; ++i) {
                acc.add(get(i));
            }
            return acc.value();
        }
    }
    T s = T(0);
    for (std::size_t i = 0; i < n; ++i) {
        s += get(i);
    }
    return s;
}

template <Arithmetic T>
[[nodiscard]] constexpr T sum(std::span<const T> values, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    const T* p = values.data();
    return sumIndexed<T>(values.size(), [p](std::size_t i) { return p[i]; }, policy);
}

template <Arithmetic T, class GetA, class GetB>
[[nodiscard]] constexpr T dotIndexed(std::size_t n, const GetA& a, const GetB& b,
                                     PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return sumIndexed<T>(n, [&](std::size_t i) { return static_cast<T>(a(i) * b(i)); }, policy);
}

} // namespace mathoryta
