#pragma once
// 숫자 형식 특성 · 허용 오차 · 근사 비교 (Base 모듈). docs/architecture/NUMERICS.md.
//
//   NumericTraits<T>        epsilon · 기본 허용 오차 · 특이 판정 계수 (std::numeric_limits 를 보완)
//   Tolerance<T>            절대 + 상대 허용 오차. approxEqual(a, b, tol)
//   ulpDistance(a, b)       float · double 의 ULP 거리 (정확성 검증용)
//   isFinite(span)          모든 원소가 유한한가
//
// 근사 비교 규칙: |a - b| <= max(absolute, relative * max(|a|, |b|)).
//   NaN 은 어떤 값과도 같지 않다. 같은 부호의 Inf 끼리는 같다.
//
// 스레드 안전: 모두 순수 함수 · 값 타입.

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>

#include <mathoryta/base/Base.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Arithmetic T>
struct NumericTraits {
    static constexpr bool isReal = Real<T>;
    static constexpr bool isInteger = Integer<T>;

    // 기계 엡실론 (정수는 0)
    [[nodiscard]] static constexpr T epsilon() noexcept {
        if constexpr (Real<T>) {
            return std::numeric_limits<T>::epsilon();
        } else {
            return T(0);
        }
    }
    // 정규화 최소 양수 · 최대 유한값
    [[nodiscard]] static constexpr T minPositive() noexcept { return std::numeric_limits<T>::min(); }
    [[nodiscard]] static constexpr T maxFinite() noexcept { return std::numeric_limits<T>::max(); }
};

template <Real T>
struct Tolerance {
    T absolute = T(0);
    T relative = T(0);

    // 정확히 같아야 한다
    [[nodiscard]] static constexpr Tolerance exact() noexcept { return {T(0), T(0)}; }
    // 기본: 절대 · 상대 모두 1024 ε (float ≈ 1.2e-4, double ≈ 2.3e-13).
    // O(1) ~ O(n) 연산을 거친 크기 1 근처 값의 비교에 맞춘다. 조건수가 큰 문제는 직접 정한다.
    [[nodiscard]] static constexpr Tolerance defaults() noexcept {
        constexpr T e = std::numeric_limits<T>::epsilon() * T(1024);
        return {e, e};
    }
    // k ε (절대 · 상대 모두)
    [[nodiscard]] static constexpr Tolerance epsilons(T k) noexcept {
        const T e = std::numeric_limits<T>::epsilon() * k;
        return {e, e};
    }
    [[nodiscard]] static constexpr Tolerance of(T absoluteTolerance, T relativeTolerance) noexcept {
        return {absoluteTolerance, relativeTolerance};
    }
};

template <Real T>
[[nodiscard]] constexpr bool approxEqual(T a, T b, Tolerance<T> tol = Tolerance<T>::defaults()) noexcept {
    if (a == b) {
        return true; // 같은 Inf 포함
    }
    if (std::isnan(a) || std::isnan(b) || std::isinf(a) || std::isinf(b)) {
        return false;
    }
    const T diff = a > b ? a - b : b - a;
    const T aa = a < T(0) ? -a : a;
    const T bb = b < T(0) ? -b : b;
    const T scale = aa > bb ? aa : bb;
    const T bound = std::max(tol.absolute, tol.relative * scale);
    return diff <= bound;
}

// 두 값 사이에 표현 가능한 부동소수점 수의 개수 (ULP 거리). NaN 이 있으면 최댓값.
// +0 과 -0 의 거리는 0. float · double 만 (long double 은 형식이 플랫폼마다 달라 지원하지 않는다).
template <class T>
    requires(std::same_as<T, float> || std::same_as<T, double>)
[[nodiscard]] constexpr std::uint64_t ulpDistance(T a, T b) noexcept {
    if (std::isnan(a) || std::isnan(b)) {
        return std::numeric_limits<std::uint64_t>::max();
    }
    using Bits = std::conditional_t<std::same_as<T, float>, std::int32_t, std::int64_t>;
    using UBits = std::make_unsigned_t<Bits>;
    auto ordered = [](T v) {
        // 부호-크기 표현을 단조 증가하는 부호 있는 정수로 바꾼다 (-0 → 0, 음수는 0 아래로)
        Bits i = std::bit_cast<Bits>(v);
        if (i < 0) {
            i = static_cast<Bits>(std::numeric_limits<Bits>::min() - i);
        }
        return i;
    };
    const Bits ia = ordered(a);
    const Bits ib = ordered(b);
    // 차이는 2^63 을 넘을 수 있으므로 부호 없는 산술로 (모듈러 뺄셈이 정확한 거리를 준다)
    const UBits d = ia > ib ? static_cast<UBits>(static_cast<UBits>(ia) - static_cast<UBits>(ib))
                            : static_cast<UBits>(static_cast<UBits>(ib) - static_cast<UBits>(ia));
    return static_cast<std::uint64_t>(d);
}

template <Real T>
[[nodiscard]] bool isFinite(std::span<const T> values) noexcept {
    return std::all_of(values.begin(), values.end(), [](T v) { return std::isfinite(v); });
}

} // namespace mathoryta
