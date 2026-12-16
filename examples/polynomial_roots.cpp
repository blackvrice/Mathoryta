// 다항식 연산과 2·3 차 방정식. 4 차 이상의 근은 v0.1.0 범위 밖 (Unsupported).
#include <mathoryta/algebra/Algebra.hpp>

#include <cstdio>

int main() {
    using namespace mathoryta;

    const Polynomial<double> p{-6.0, 11.0, -6.0, 1.0}; // (x-1)(x-2)(x-3), 오름차순 계수
    std::printf("p(4) = %g, p'(x) degree = %d\n", p(4.0), p.derivative().degree());
    if (auto roots = p.realRoots()) {
        for (double r : roots->roots()) {
            std::printf("root %g\n", r);
        }
    }

    // 상쇄 오차에 안정적인 2 차 해법: 작은 근도 정확하다
    if (auto q = solveQuadratic(1.0, -1e8, 1.0)) {
        std::printf("x^2 - 1e8 x + 1: roots %.17g and %.17g\n", q->values[0], q->values[1]);
    }

    const Polynomial<double> quartic{1.0, 0.0, 0.0, 0.0, 1.0};
    if (auto r = quartic.realRoots(); !r) {
        std::printf("quartic roots -> %s\n", describe(r.error()).c_str());
    }
    return 0;
}
