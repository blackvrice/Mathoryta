// Statistics 모듈 하나만 링크하는 소비자.
#include <mathoryta/statistics/Statistics.hpp>

#include <cstdio>
#include <vector>

int main() {
    using namespace mathoryta;
    const std::vector<double> d{2, 4, 4, 4, 5, 5, 7, 9};
    const bool ok = *variance(d, VarianceKind::Population) == 4.0 && *median(d) == 4.5;
    std::printf("%s\n", ok ? "consumer_statistics OK" : "consumer_statistics FAILED");
    return ok ? 0 : 1;
}
