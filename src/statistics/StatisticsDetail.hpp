#pragma once
// Statistics 내부 공용 도구 (설치하지 않는다).
#include <cmath>
#include <cstddef>
#include <span>
#include <vector>

#include <mathoryta/base/Policy.hpp>
#include <mathoryta/base/Summation.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE::detail {

template <class T>
bool hasNaN(std::span<const T> x) noexcept {
    for (const T v : x) {
        if (std::isnan(v)) {
            return true;
        }
    }
    return false;
}

// 정렬된 v 의 7 형 분위수
template <class T>
T sortedQuantile(const std::vector<T>& v, T p) noexcept {
    const std::size_t n = v.size();
    if (n == 1) {
        return v[0];
    }
    const T h = static_cast<T>(n - 1) * p;
    const T fl = std::floor(h);
    std::size_t lo = static_cast<std::size_t>(fl);
    if (lo >= n - 1) {
        return v[n - 1];
    }
    const T frac = h - fl;
    if (frac == T(0)) {
        return v[lo];
    }
    return v[lo] + frac * (v[lo + 1] - v[lo]);
}

// 보정 2-패스 중심 적률 합: m2 = Σd² − (Σd)²/n, m3 = Σd³, m4 = Σd⁴ (d = x − x̄)
template <class T>
struct CentralMoments {
    T mean = T(0);
    T m2 = T(0);
    T m3 = T(0);
    T m4 = T(0);
};

template <class T>
CentralMoments<T> centralMoments(std::span<const T> x, PrecisionPolicy policy, int order) noexcept {
    CentralMoments<T> r;
    const T n = static_cast<T>(x.size());
    r.mean = sum(x, policy) / n;
    const T m = r.mean;
    const T s1 = sumIndexed<T>(x.size(), [&](std::size_t i) { return x[i] - m; }, policy);
    const T s2 = sumIndexed<T>(x.size(), [&](std::size_t i) { const T d = x[i] - m; return d * d; }, policy);
    r.m2 = s2 - s1 * s1 / n;
    if (r.m2 < T(0)) {
        r.m2 = T(0);
    }
    if (order >= 3) {
        r.m3 = sumIndexed<T>(x.size(), [&](std::size_t i) { const T d = x[i] - m; return d * d * d; }, policy);
    }
    if (order >= 4) {
        r.m4 = sumIndexed<T>(x.size(), [&](std::size_t i) { const T d = x[i] - m; const T d2 = d * d; return d2 * d2; }, policy);
    }
    return r;
}

} // namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE::detail
