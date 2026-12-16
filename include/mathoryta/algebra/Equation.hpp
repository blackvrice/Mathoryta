#pragma once
// 1 · 2 · 3 차 스칼라 방정식의 근 (Algebra 모듈). docs/algorithms/POLYNOMIAL_EQUATIONS.md
//
//   solveLinear(a, b)               a x + b = 0
//   solveQuadratic(a, b, c)         a x² + b x + c = 0          (a = 0 이면 1 차로)
//   solveQuadraticComplex(a, b, c)  복소수 근 두 개 (a ≠ 0)
//   solveCubic(a, b, c, d)          a x³ + b x² + c x + d = 0   (a = 0 이면 2 차로)
//
// 결과 RealRoots: 서로 다른 실근을 오름차순으로 (중근은 한 번). 실근이 없으면 count = 0 (오류가 아니다).
// 오류: 0 = 0 처럼 해가 무한히 많으면 DomainError, 계수에 NaN · Inf 가 있으면 NonFiniteInput.
//
// 수치 안정성:
//   - 2 차: 상쇄를 피하는 식 q = -(b + sign(b)·√Δ)/2, x₁ = q/a, x₂ = c/q. Δ = b² - 4ac 는 fma 로 계산해
//     b² ≈ 4ac 일 때의 상쇄 오차를 줄인다.
//   - 3 차: 정규화 → 축약 3 차식 (Cardano / 삼각 해법) → 원래 식에 뉴턴 보정 2 회 (잔차가 줄 때만 채택).
//     판별식이 0 근처 (중근) 면 결과의 상대 오차는 √ε 수준까지 나빠질 수 있다 (문제 자체의 조건수).
// float · double · long double 로 컴파일되어 있다 (StandardReal).
//
// 스레드 안전: 순수 함수.

#include <array>
#include <complex>
#include <cstddef>
#include <span>

#include <mathoryta/base/MathError.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <StandardReal T>
struct RealRoots {
    std::array<T, 3> values{};
    std::size_t count = 0;

    [[nodiscard]] constexpr std::span<const T> roots() const noexcept { return std::span<const T>(values.data(), count); }
    [[nodiscard]] constexpr bool empty() const noexcept { return count == 0; }
};

template <StandardReal T>
[[nodiscard]] MathResult<RealRoots<T>> solveLinear(T a, T b) noexcept;

template <StandardReal T>
[[nodiscard]] MathResult<RealRoots<T>> solveQuadratic(T a, T b, T c) noexcept;

// a = 0 이면 InvalidArgument (2 차식이 아니다). 실근이면 허수부 0.
template <StandardReal T>
[[nodiscard]] MathResult<std::array<std::complex<T>, 2>> solveQuadraticComplex(T a, T b, T c) noexcept;

template <StandardReal T>
[[nodiscard]] MathResult<RealRoots<T>> solveCubic(T a, T b, T c, T d) noexcept;

} // namespace mathoryta
