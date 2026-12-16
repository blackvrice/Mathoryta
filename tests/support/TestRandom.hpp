#pragma once
// 시험용 결정론 데이터 생성기. Axiontela 0.1.0 CounterRng(정수 수열이 플랫폼 무관하게 같다) 위에
// double 균등 분포를 만든다. 결과 double 은 (u64 >> 11) · 2^-53 이라 모든 플랫폼에서 비트 단위로 같다.
#include <axiontela/random/CounterRng.hpp>

#include <mathoryta/linalg/DynamicMatrix.hpp>
#include <mathoryta/linalg/DynamicVector.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

namespace mathoryta::test {

class Random {
public:
    explicit Random(std::uint64_t seed) noexcept : m_rng(seed) {}

    // [0, 1)
    [[nodiscard]] double unit() noexcept { return static_cast<double>(m_rng.nextU64() >> 11) * 0x1.0p-53; }
    // [lo, hi)
    [[nodiscard]] double uniform(double lo, double hi) noexcept { return lo + (hi - lo) * unit(); }
    [[nodiscard]] std::uint32_t below(std::uint32_t n) noexcept { return m_rng.below(n); }

    [[nodiscard]] std::vector<double> vector(std::size_t n, double lo = -1.0, double hi = 1.0) {
        std::vector<double> v(n);
        for (auto& x : v) {
            x = uniform(lo, hi);
        }
        return v;
    }

    [[nodiscard]] DynamicMatrix<double> matrix(std::size_t rows, std::size_t cols, double lo = -1.0, double hi = 1.0) {
        DynamicMatrix<double> m(rows, cols);
        for (std::size_t i = 0; i < rows; ++i) {
            for (std::size_t j = 0; j < cols; ++j) {
                m(i, j) = uniform(lo, hi);
            }
        }
        return m;
    }

    // 대각 지배 행렬 — 조건수가 작고 항상 정칙
    [[nodiscard]] DynamicMatrix<double> wellConditioned(std::size_t n) {
        auto m = matrix(n, n);
        for (std::size_t i = 0; i < n; ++i) {
            m(i, i) += static_cast<double>(n);
        }
        return m;
    }

private:
    axiontela::random::CounterRng m_rng;
};

} // namespace mathoryta::test
