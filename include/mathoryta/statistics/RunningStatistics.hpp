#pragma once
// 온라인 (한 번 순회 · 스트리밍) 통계 (Statistics 모듈). docs/algorithms/STATISTICS.md
//
// RunningStatistics<T>: 값을 하나씩 넣으며 개수 · 평균 · 분산 · 왜도 · 첨도 · 최소 · 최대를 유지한다. 메모리 O(1).
//   - 갱신: Welford (1962) 의 평균 · M₂ 갱신을 3 · 4 차 중심 적률까지 확장한 식 (Terriberry 2007, Pébay 2008).
//   - merge: 두 누적기를 합친다 (Chan · Golub · LeVeque 1979 / Pébay) — 데이터를 나눠 따로 모은 뒤 합칠 수 있다
//     (병렬 · 분산 처리). 합친 결과는 한 번에 넣은 결과와 반올림 오차 범위에서 같다 (비트 단위로 같지는 않다).
//   - NaN 을 넣으면 평균 · 적률이 NaN 이 된다 (전파). 최소 · 최대는 NaN 을 무시한다.
//   - 정확도: 갱신 알고리즘의 분산 상대 오차 한계는 n·κ·ε (κ = √(1 + x̄²/s²), Chan · Golub · LeVeque 1983) 로
//     일괄 함수 variance() 의 보정 2-패스 (nε + n²ε²κ²) 보다 약하다. 오프셋이 큰 데이터 (κ ≫ 1) 를 모두 갖고 있다면
//     variance() 가 더 정확하다 (tests/accuracy: κ ≈ 3.5e6 에서 2-패스 1.5e-15, Welford 8e-11).
//
// 스레드 안전: 값 타입. 한 객체를 여러 스레드가 동시에 add 하면 안 된다 — 스레드마다 하나씩 두고 merge 한다.
//
//   mathoryta::RunningStatistics<double> rs;
//   for (double x : samples) rs.add(x);
//   double m = rs.mean();
//   auto s = rs.standardDeviation();   // MathResult (n < 2 → InsufficientData)

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/statistics/Descriptive.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Real T>
class RunningStatistics {
public:
    constexpr void add(T x) noexcept {
        const T n1 = static_cast<T>(m_count);
        ++m_count;
        const T n = static_cast<T>(m_count);
        const T delta = x - m_mean;
        const T deltaN = delta / n;
        const T deltaN2 = deltaN * deltaN;
        const T term1 = delta * deltaN * n1;
        m_mean += deltaN;
        m_m4 += term1 * deltaN2 * (n * n - T(3) * n + T(3)) + T(6) * deltaN2 * m_m2 - T(4) * deltaN * m_m3;
        m_m3 += term1 * deltaN * (n - T(2)) - T(3) * deltaN * m_m2;
        m_m2 += term1;
        if (!std::isnan(x)) {
            m_min = x < m_min ? x : m_min;
            m_max = x > m_max ? x : m_max;
        }
    }

    constexpr void merge(const RunningStatistics& o) noexcept {
        if (o.m_count == 0) {
            return;
        }
        if (m_count == 0) {
            *this = o;
            return;
        }
        const T na = static_cast<T>(m_count);
        const T nb = static_cast<T>(o.m_count);
        const T n = na + nb;
        const T delta = o.m_mean - m_mean;
        const T delta2 = delta * delta;
        const T delta3 = delta2 * delta;
        const T delta4 = delta2 * delta2;
        const T mean = m_mean + delta * nb / n;
        const T m2 = m_m2 + o.m_m2 + delta2 * na * nb / n;
        const T m3 = m_m3 + o.m_m3 + delta3 * na * nb * (na - nb) / (n * n) + T(3) * delta * (na * o.m_m2 - nb * m_m2) / n;
        const T m4 = m_m4 + o.m_m4 + delta4 * na * nb * (na * na - na * nb + nb * nb) / (n * n * n) +
                     T(6) * delta2 * (na * na * o.m_m2 + nb * nb * m_m2) / (n * n) + T(4) * delta * (na * o.m_m3 - nb * m_m3) / n;
        m_count += o.m_count;
        m_mean = mean;
        m_m2 = m2;
        m_m3 = m3;
        m_m4 = m4;
        m_min = o.m_min < m_min ? o.m_min : m_min;
        m_max = o.m_max > m_max ? o.m_max : m_max;
    }

    constexpr void reset() noexcept { *this = RunningStatistics{}; }

    [[nodiscard]] constexpr std::uint64_t count() const noexcept { return m_count; }
    // 개수가 0 이면 NaN
    [[nodiscard]] constexpr T mean() const noexcept {
        return m_count == 0 ? std::numeric_limits<T>::quiet_NaN() : m_mean;
    }
    // 유한한 값이 하나도 없으면 +Inf / −Inf
    [[nodiscard]] constexpr T min() const noexcept { return m_min; }
    [[nodiscard]] constexpr T max() const noexcept { return m_max; }

    [[nodiscard]] MathResult<T> variance(VarianceKind kind = VarianceKind::Sample) const noexcept {
        if (m_count == 0) {
            return makeMathError(MathErrorCode::EmptyInput, "RunningStatistics: no values");
        }
        if (kind == VarianceKind::Sample) {
            if (m_count < 2) {
                return makeMathError(MathErrorCode::InsufficientData, "RunningStatistics: sample variance needs n >= 2");
            }
            return m_m2 / static_cast<T>(m_count - 1);
        }
        return m_m2 / static_cast<T>(m_count);
    }

    [[nodiscard]] MathResult<T> standardDeviation(VarianceKind kind = VarianceKind::Sample) const noexcept {
        auto v = variance(kind);
        if (!v) {
            return v;
        }
        return std::sqrt(*v);
    }

    // 모집단 왜도 g₁ (표본 보정은 Descriptive::skewness 와 같은 식)
    [[nodiscard]] MathResult<T> skewness(VarianceKind kind = VarianceKind::Sample) const noexcept {
        const std::uint64_t minimum = kind == VarianceKind::Sample ? 3u : 1u;
        if (m_count < minimum) {
            return makeMathError(m_count == 0 ? MathErrorCode::EmptyInput : MathErrorCode::InsufficientData,
                                 "RunningStatistics: not enough values for skewness");
        }
        if (m_m2 == T(0)) {
            return makeMathError(MathErrorCode::DomainError, "RunningStatistics: zero variance");
        }
        const T n = static_cast<T>(m_count);
        const T g1 = std::sqrt(n) * m_m3 / std::pow(m_m2, T(1.5));
        if (kind == VarianceKind::Population) {
            return g1;
        }
        return g1 * std::sqrt(n * (n - T(1))) / (n - T(2));
    }

    // 초과 첨도
    [[nodiscard]] MathResult<T> kurtosis(VarianceKind kind = VarianceKind::Sample) const noexcept {
        const std::uint64_t minimum = kind == VarianceKind::Sample ? 4u : 1u;
        if (m_count < minimum) {
            return makeMathError(m_count == 0 ? MathErrorCode::EmptyInput : MathErrorCode::InsufficientData,
                                 "RunningStatistics: not enough values for kurtosis");
        }
        if (m_m2 == T(0)) {
            return makeMathError(MathErrorCode::DomainError, "RunningStatistics: zero variance");
        }
        const T n = static_cast<T>(m_count);
        const T g2 = n * m_m4 / (m_m2 * m_m2) - T(3);
        if (kind == VarianceKind::Population) {
            return g2;
        }
        return ((n + T(1)) * g2 + T(6)) * (n - T(1)) / ((n - T(2)) * (n - T(3)));
    }

private:
    std::uint64_t m_count = 0;
    T m_mean = T(0);
    T m_m2 = T(0);
    T m_m3 = T(0);
    T m_m4 = T(0);
    T m_min = std::numeric_limits<T>::infinity();
    T m_max = -std::numeric_limits<T>::infinity();
};

} // namespace mathoryta
