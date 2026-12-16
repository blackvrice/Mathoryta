// 전체 SDK 소비자: 버전 · ABI 정보, 모든 모듈, Axiontela 상호 운용.
#include <mathoryta/Mathoryta.hpp>
#include <mathoryta/linalg/AxiontelaInterop.hpp>

#include <cmath>
#include <cstdio>
#include <vector>

int main() {
    using namespace mathoryta;
    int failures = 0;
    auto check = [&](bool ok, const char* what) {
        if (!ok) {
            std::printf("FAILED: %s\n", what);
            ++failures;
        }
    };

    const MathVersion v = version();
    std::printf("Mathoryta %d.%d.%d (abi %s, commit %.*s, Axiontela %.*s)\n", v.major, v.minor, v.patch, MATHORYTA_ABI_TAG,
                static_cast<int>(v.gitCommit.size()), v.gitCommit.data(), static_cast<int>(v.axiontelaVersion.size()),
                v.axiontelaVersion.data());
    check(isAbiCompatible(v), "header/library ABI (MAJOR.MINOR) agree");
    check(v.axiontelaVersion == MATHORYTA_AXIONTELA_VERSION_STRING, "library and headers built against the same Axiontela");

    // 선형대수
    const DynamicMatrix<double> a(2, 2, {2, 1, 1, 3});
    auto x = solve(a, DynamicVector<double>{3, 5});
    check(x && std::abs((*x)[0] - 0.8) < 1e-15 && std::abs((*x)[1] - 1.4) < 1e-15, "solve");
    check(determinant(a) && *determinant(a) == 5.0, "determinant");

    // Axiontela 상호 운용 (Mat4 는 열 우선, FixedMatrix 는 행 우선 — 변환이 원소 위치를 지킨다)
    axiontela::Mat4 m = axiontela::Mat4::identity();
    m.columns[3].x = 7.0f; // (행 0, 열 3)
    const auto fm = toFixed(m);
    check(fm(0, 3) == 7.0f && toAxiontela(fm).at(0, 3) == 7.0f, "Mat4 interop");

    // 대수 · 기하 · 통계
    auto roots = solveQuadratic(1.0, -3.0, 2.0);
    check(roots && roots->count == 2 && roots->values[0] == 1.0, "quadratic");
    const std::vector<Point2<double>> sq{{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    check(polygonArea(std::span<const Point2<double>>(sq)) == 1.0, "polygon area");
    check(*mean(std::vector<double>{1, 2, 3, 4}) == 2.5, "mean");

    // 오류는 Axiontela Error 로도 변환된다
    const auto err = toAxiontelaError(makeMathError(MathErrorCode::SingularMatrix, "x").error());
    check(!err.message.empty(), "toAxiontelaError");

    std::printf("%s\n", failures == 0 ? "consumer_full OK" : "consumer_full FAILED");
    return failures == 0 ? 0 : 1;
}
