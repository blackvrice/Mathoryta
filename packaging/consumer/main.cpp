#include <mathoryta/linalg/LinearAlgebra.hpp>
#include <mathoryta/statistics/Statistics.hpp>

#include <cstdio>
#include <vector>

int main() {
    using namespace mathoryta;
    const DynamicMatrix<double> a(2, 2, {4, 1, 1, 3});
    auto x = solve(a, DynamicVector<double>{1, 2});
    auto m = mean(std::vector<double>{1.0, 2.0, 6.0});
    if (!x || !m) {
        return 1;
    }
    std::printf("x = (%g, %g), mean = %g\n", (*x)[0], (*x)[1], *m);
    return 0;
}
