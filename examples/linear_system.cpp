// 선형계 풀이 · 행렬식 · 역행렬 · 조건수, 그리고 외부 버퍼를 복사 없이 MatrixView 로 감싸기.
#include <mathoryta/linalg/LinearAlgebra.hpp>

#include <cstdio>

int main() {
    using namespace mathoryta;

    const DynamicMatrix<double> a(3, 3, {4, -2, 1, -2, 4, -2, 1, -2, 4});
    const DynamicVector<double> b{11, -16, 17};

    auto x = solve(a, b);
    if (!x) {
        std::printf("solve failed: %s\n", describe(x.error()).c_str());
        return 1;
    }
    std::printf("x = [%g, %g, %g]\n", (*x)[0], (*x)[1], (*x)[2]);
    std::printf("det(A) = %g, cond1(A) = %g\n", *determinant(a), *conditionNumber(a));

    // 특이 행렬은 예외가 아니라 MathError 로 보고된다
    const DynamicMatrix<double> s(2, 2, {1, 2, 2, 4});
    if (auto inv = inverse(s); !inv) {
        std::printf("inverse(singular) -> %s\n", describe(inv.error()).c_str());
    }

    // 열 우선(column-major) 외부 버퍼를 복사 없이 본다
    double external[6] = {1, 4, 2, 5, 3, 6}; // 2x3, 열 우선
    const auto view = MatrixView<const double>::columnMajor(external, 2, 3);
    std::printf("external(1,2) = %g, Frobenius = %g\n", view(1, 2), norm(view));

    // 고정 크기: 3x3 이하는 닫힌 식, 할당 없음
    const FixedMatrix<float, 2, 2> m{{2.0f, 1.0f, 1.0f, 3.0f}};
    std::printf("det(fixed) = %g\n", static_cast<double>(determinant(m)));
    return 0;
}
