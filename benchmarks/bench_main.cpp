// Mathoryta 기초 벤치마크. 외부 의존 없이 std::chrono 로 측정한다.
// 각 항목은 워밍업 1 회 후 반복 측정하고, 반복 중 최솟값(min)과 중앙값(median)을 보고한다.
// 같은 실행 파일 안의 단순 구현(naive)을 기준선으로 함께 측정한다 — 다른 라이브러리와의 비교가 아니다.
//   mathoryta_bench [--quick]
#include <axiontela/random/CounterRng.hpp>

#include <mathoryta/Mathoryta.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

using namespace mathoryta;

namespace {

volatile double g_sink = 0.0; // 최적화기가 계산을 지우지 못하게 결과를 흘려보낸다

struct Timing {
    double minNs = 0.0;
    double medianNs = 0.0;
};

Timing measure(int repetitions, const std::function<double()>& body) {
    g_sink = g_sink + body(); // 워밍업
    std::vector<double> samples;
    samples.reserve(static_cast<std::size_t>(repetitions));
    for (int r = 0; r < repetitions; ++r) {
        const auto t0 = std::chrono::steady_clock::now();
        const double v = body();
        const auto t1 = std::chrono::steady_clock::now();
        g_sink = g_sink + v;
        samples.push_back(std::chrono::duration<double, std::nano>(t1 - t0).count());
    }
    std::sort(samples.begin(), samples.end());
    return {samples.front(), samples[samples.size() / 2]};
}

void report(const std::string& name, const Timing& t, double work, const char* unit) {
    // work: 한 번 실행의 작업량 (flop 또는 원소 수). unit 은 그 단위 / 초.
    const double rate = work / (t.minNs * 1e-9);
    std::printf("| %-44s | %12.1f | %12.1f | %10.3f %s |\n", name.c_str(), t.minNs / 1e3, t.medianNs / 1e3, rate / 1e9, unit);
}

class Rng {
public:
    explicit Rng(std::uint64_t seed) : m_rng(seed) {}
    double next() { return static_cast<double>(m_rng.nextU64() >> 11) * 0x1.0p-53 * 2.0 - 1.0; }

private:
    axiontela::random::CounterRng m_rng;
};

DynamicMatrix<double> randomMatrix(Rng& rng, std::size_t r, std::size_t c, double diagonalBoost = 0.0) {
    DynamicMatrix<double> m(r, c);
    for (std::size_t i = 0; i < r; ++i) {
        for (std::size_t j = 0; j < c; ++j) {
            m(i, j) = rng.next() + (i == j ? diagonalBoost : 0.0);
        }
    }
    return m;
}

// 기준선: 교과서식 i-j-k 삼중 루프
void naiveGemm(const DynamicMatrix<double>& a, const DynamicMatrix<double>& b, DynamicMatrix<double>& c) {
    for (std::size_t i = 0; i < a.rows(); ++i) {
        for (std::size_t j = 0; j < b.cols(); ++j) {
            double s = 0.0;
            for (std::size_t k = 0; k < a.cols(); ++k) {
                s += a(i, k) * b(k, j);
            }
            c(i, j) = s;
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    const bool quick = argc > 1 && std::strcmp(argv[1], "--quick") == 0;
    const int reps = quick ? 3 : 15;
    Rng rng(0xbe9c4);

    std::printf("Mathoryta %s benchmarks (%s, deterministic build: %d)\n", MATHORYTA_VERSION_STRING,
#ifdef NDEBUG
                "NDEBUG",
#else
                "DEBUG — numbers are not meaningful",
#endif
                MATHORYTA_DETERMINISTIC_BUILD);
    std::printf("| %-44s | %12s | %12s | %15s |\n", "benchmark", "min (us)", "median (us)", "throughput");
    std::printf("|%s|%s|%s|%s|\n", std::string(46, '-').c_str(), std::string(14, '-').c_str(), std::string(14, '-').c_str(),
                std::string(17, '-').c_str());

    // --- 행렬 곱 ---------------------------------------------------------------------------------
    for (std::size_t n : {32u, 128u, 256u, 512u}) {
        if (quick && n > 256) {
            continue;
        }
        const auto a = randomMatrix(rng, n, n);
        const auto b = randomMatrix(rng, n, n);
        DynamicMatrix<double> c(n, n);
        const double flops = 2.0 * static_cast<double>(n) * static_cast<double>(n) * static_cast<double>(n);
        const int r = n >= 512 ? std::max(3, reps / 3) : reps;
        report("gemm " + std::to_string(n) + "^3 (Mathoryta multiplyInto)",
               measure(r, [&] {
                   (void)multiplyInto(a.view(), b.view(), c.view());
                   return c(0, 0);
               }),
               flops, "GFLOP/s");
        report("gemm " + std::to_string(n) + "^3 (naive i-j-k baseline)",
               measure(r, [&] {
                   naiveGemm(a, b, c);
                   return c(0, 0);
               }),
               flops, "GFLOP/s");
    }

    // --- 행렬-벡터 · 내적 ---------------------------------------------------------------------------
    {
        const std::size_t n = 1024;
        const auto a = randomMatrix(rng, n, n);
        DynamicVector<double> x(n, 1.0), y(n);
        report("gemv 1024x1024", measure(reps, [&] {
                   (void)multiplyInto(a.view(), x.view(), y.view());
                   return y[0];
               }),
               2.0 * n * n, "GFLOP/s");
    }
    {
        const std::size_t n = 1u << 20;
        DynamicVector<double> x(n), y(n);
        for (std::size_t i = 0; i < n; ++i) {
            x[i] = rng.next();
            y[i] = rng.next();
        }
        for (auto [policy, name] : {std::pair{PrecisionPolicy::Fast, "Fast"}, std::pair{PrecisionPolicy::Balanced, "Balanced"},
                                    std::pair{PrecisionPolicy::Accurate, "Accurate"}}) {
            report(std::string("dot 2^20 (") + name + ")", measure(reps, [&] { return *dot(x.view(), y.view(), policy); }), 2.0 * n,
                   "GFLOP/s");
        }
    }

    // --- LU 기반 -----------------------------------------------------------------------------------
    for (std::size_t n : {16u, 100u, 300u}) {
        const auto a = randomMatrix(rng, n, n, static_cast<double>(n));
        const double luFlops = 2.0 / 3.0 * static_cast<double>(n) * static_cast<double>(n) * static_cast<double>(n);
        report("determinant " + std::to_string(n) + "x" + std::to_string(n), measure(reps, [&] { return *determinant(a); }), luFlops,
               "GFLOP/s");
        report("inverse " + std::to_string(n) + "x" + std::to_string(n), measure(n >= 300 ? std::max(3, reps / 3) : reps, [&] {
                   return (*inverse(a))(0, 0);
               }),
               2.0 * static_cast<double>(n) * static_cast<double>(n) * static_cast<double>(n), "GFLOP/s");
    }
    {
        const FixedMatrix<double, 4, 4> m{{4, 1, 0, 2, 1, 5, 1, 0, 0, 1, 6, 1, 2, 0, 1, 7}};
        report("inverse FixedMatrix<double,4,4> x1000", measure(reps, [&] {
                   double s = 0.0;
                   for (int i = 0; i < 1000; ++i) {
                       s += (*inverse(m))(0, 0);
                   }
                   return s;
               }),
               1000.0, "G inv/s");
    }

    // --- 통계 ---------------------------------------------------------------------------------------
    {
        const std::size_t n = 1u << 20;
        std::vector<double> v(n);
        for (auto& x : v) {
            x = rng.next() + 1e3;
        }
        for (auto [policy, name] : {std::pair{PrecisionPolicy::Fast, "Fast"}, std::pair{PrecisionPolicy::Balanced, "Balanced"},
                                    std::pair{PrecisionPolicy::Accurate, "Accurate"}}) {
            report(std::string("mean 2^20 (") + name + ")", measure(reps, [&] { return *mean(v, policy); }), static_cast<double>(n),
                   "G elem/s");
            report(std::string("variance 2^20 (") + name + ")",
                   measure(reps, [&] { return *variance(v, VarianceKind::Sample, policy); }), static_cast<double>(n), "G elem/s");
        }
        report("RunningStatistics::add 2^20", measure(reps, [&] {
                   RunningStatistics<double> rs;
                   for (double x : v) {
                       rs.add(x);
                   }
                   return rs.mean();
               }),
               static_cast<double>(n), "G elem/s");
        report("median 2^20 (copy + nth_element)", measure(std::max(3, reps / 3), [&] { return *median(v); }), static_cast<double>(n),
               "G elem/s");
    }

    // --- 대수 · 기하 -----------------------------------------------------------------------------------
    {
        std::vector<double> coeffs(4096);
        for (auto& c : coeffs) {
            c = rng.next();
        }
        report("solveCubic x4096/4", measure(reps, [&] {
                   double s = 0.0;
                   for (std::size_t i = 0; i + 3 < coeffs.size(); i += 4) {
                       auto r = solveCubic(coeffs[i] + 2.0, coeffs[i + 1], coeffs[i + 2], coeffs[i + 3]);
                       s += r ? r->values[0] : 0.0;
                   }
                   return s;
               }),
               1024.0, "G solve/s");
        const Polynomial<double> p(std::span<const double>(coeffs.data(), 64));
        report("Polynomial deg 63 evaluate x1000", measure(reps, [&] {
                   double s = 0.0;
                   for (int i = 0; i < 1000; ++i) {
                       s += p(0.001 * i);
                   }
                   return s;
               }),
               1000.0 * 2.0 * 63.0, "GFLOP/s");
    }
    {
        std::vector<Point2<double>> poly;
        const std::size_t n = 1u << 16;
        for (std::size_t i = 0; i < n; ++i) {
            const double t = 6.283185307179586 * static_cast<double>(i) / static_cast<double>(n);
            poly.push_back(Point2<double>{std::cos(t), std::sin(t)});
        }
        report("polygonArea 2^16 vertices", measure(reps, [&] { return polygonArea(std::span<const Point2<double>>(poly)); }),
               static_cast<double>(n), "G vert/s");
        const Triangle<double, 3> tri{Point3<double>{0, 0, 0}, Point3<double>{1, 0, 0}, Point3<double>{0, 1, 0}};
        report("closestPoint(triangle) x10000", measure(reps, [&] {
                   double s = 0.0;
                   for (int i = 0; i < 10000; ++i) {
                       s += closestPoint(tri, Point3<double>{0.0001 * i, 0.5, 1.0})[0];
                   }
                   return s;
               }),
               10000.0, "G query/s");
    }
    std::printf("(sink checksum consumed: %d)\n", static_cast<double>(g_sink) == 0.0 ? 0 : 1);
    return 0;
}
