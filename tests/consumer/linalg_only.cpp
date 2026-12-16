// LinearAlgebra 모듈 하나만 링크하는 소비자.
#include <mathoryta/linalg/LinearAlgebra.hpp>

#include <cstdio>

int main() {
    using namespace mathoryta;
    const FixedMatrix<double, 3, 3> m{{2, 0, 0, 0, 3, 0, 0, 0, 4}};
    auto inv = inverse(m);
    const bool ok = inv && (*inv)(2, 2) == 0.25 && determinant(m) == 24.0;
    std::printf("%s\n", ok ? "consumer_linalg OK" : "consumer_linalg FAILED");
    return ok ? 0 : 1;
}
