// Algebra 모듈 하나만 링크하는 소비자 (LinearAlgebra · Axiontela Math 없이).
#include <mathoryta/algebra/Algebra.hpp>

#include <cstdio>

int main() {
    using namespace mathoryta;
    const Polynomial<double> p{-2.0, 0.0, 1.0}; // x² - 2
    auto d = p.derivative();
    const bool ok = p(2.0) == 2.0 && d(1.0) == 2.0 && p.realRoots() && p.realRoots()->count == 2;
    std::printf("%s\n", ok ? "consumer_algebra OK" : "consumer_algebra FAILED");
    return ok ? 0 : 1;
}
