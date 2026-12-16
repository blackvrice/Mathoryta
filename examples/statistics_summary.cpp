// 기술 통계 · 상관 · 회귀 · 누적 통계. NaN 정책: 산술 통계는 전파, 순서 통계는 NonFiniteInput.
#include <mathoryta/statistics/Statistics.hpp>

#include <cstdio>
#include <limits>
#include <vector>

int main() {
    using namespace mathoryta;

    const std::vector<double> x{1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    const std::vector<double> y{2.1, 3.9, 6.2, 7.8, 10.1, 12.0};

    std::printf("mean = %g, sample sd = %g, median = %g, p90 = %g\n", *mean(y), *standardDeviation(y), *median(y),
                *percentile(y, 90.0));
    std::printf("pearson = %.6f, spearman = %.6f\n", *pearson(x, y), *spearman(x, y));

    if (auto fit = linearRegression(x, y)) {
        std::printf("y = %.4f + %.4f x  (R^2 = %.6f)\n", fit->intercept, fit->slope, fit->rSquared);
    }

    // 결측값(NaN)이 섞인 데이터: 먼저 걸러낸다
    const std::vector<double> dirty{1.0, std::numeric_limits<double>::quiet_NaN(), 3.0};
    if (auto m = median(dirty); !m) {
        std::printf("median(dirty) -> %s; after removeNonFinite: %g\n", describe(m.error()).c_str(), *median(removeNonFinite(dirty)));
    }

    // 스트리밍: 값을 저장하지 않고 평균 · 분산을 갱신
    RunningStatistics<double> rs;
    for (double v : y) {
        rs.add(v);
    }
    std::printf("running: n = %llu, mean = %g, variance = %g\n", static_cast<unsigned long long>(rs.count()), rs.mean(), *rs.variance());
    return 0;
}
