// Statistics 모듈 단위 시험 (Mathoryta::Statistics 만 링크).
#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <limits>
#include <span>
#include <vector>

#include <mathoryta/linalg/DynamicVector.hpp>
#include <mathoryta/statistics/Statistics.hpp>

using namespace mathoryta;
using Vec = std::vector<double>;

namespace {
const double kNaN = std::numeric_limits<double>::quiet_NaN();
const double kInf = std::numeric_limits<double>::infinity();
} // namespace

TEST_CASE("Means: arithmetic, weighted, geometric, harmonic") {
    const Vec x{2, 4, 4, 4, 5, 5, 7, 9};
    CHECK(*mean(x) == 5.0);
    CHECK(*weightedMean(Vec{1, 2, 3}, Vec{3, 2, 1}) == doctest::Approx(10.0 / 6.0));
    CHECK(*geometricMean(Vec{1, 3, 9}) == doctest::Approx(3.0));
    CHECK(*harmonicMean(Vec{1, 2, 4}) == doctest::Approx(3.0 / 1.75));
    CHECK(*geometricMean(Vec{0, 3}) == 0.0);
    CHECK(*harmonicMean(Vec{0, 3}) == 0.0);
    // 곱이 넘치는 데이터도 로그 평균으로 계산된다
    CHECK(*geometricMean(Vec{1e200, 1e200, 1e200}) == doctest::Approx(1e200));
    CHECK(mean(Vec{}).error().code == MathErrorCode::EmptyInput);
    CHECK(geometricMean(Vec{-1, 2}).error().code == MathErrorCode::DomainError);
    CHECK(weightedMean(Vec{1, 2}, Vec{1}).error().code == MathErrorCode::DimensionMismatch);
    CHECK(weightedMean(Vec{1, 2}, Vec{-1, 2}).error().code == MathErrorCode::DomainError);
    CHECK(weightedMean(Vec{1, 2}, Vec{0, 0}).error().code == MathErrorCode::DivisionByZero);
    CHECK(std::isnan(*mean(Vec{1, kNaN})));                  // NaN 전파
    // 다른 컨테이너 · 원소형
    const std::array<float, 3> fa{1.f, 2.f, 3.f};
    CHECK(*mean(fa) == 2.0f);
    CHECK(*mean(DynamicVector<double>{1, 2, 3}) == 2.0);
    CHECK(*mean(std::span<const long double>(std::vector<long double>{1, 2}.data(), 2)) == 1.5L);
}

TEST_CASE("Order statistics: median, mode, quantile, percentile, min, max, range") {
    CHECK(*median(Vec{3, 1, 2}) == 2.0);
    CHECK(*median(Vec{4, 1, 3, 2}) == 2.5);
    CHECK(*median(Vec{5}) == 5.0);
    CHECK(*mode(Vec{1, 2, 2, 3, 3}) == 2.0); // 동률이면 작은 값
    CHECK(*mode(Vec{7}) == 7.0);
    const Vec x{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
    CHECK(*quantile(x, 0.0) == 1.0);
    CHECK(*quantile(x, 1.0) == 10.0);
    CHECK(*quantile(x, 0.25) == doctest::Approx(3.25)); // NumPy 기본 (7 형)
    CHECK(*percentile(x, 90.0) == doctest::Approx(9.1));
    auto qs = quantiles(x, Vec{0.1, 0.5, 0.9});
    REQUIRE(qs);
    CHECK((*qs)[1] == 5.5);
    CHECK(*minimum(x) == 1.0);
    CHECK(*maximum(x) == 10.0);
    CHECK(*range(x) == 9.0);
    CHECK(quantile(x, 1.5).error().code == MathErrorCode::DomainError);
    CHECK(quantile(x, kNaN).error().code == MathErrorCode::DomainError);
    CHECK(median(Vec{1, kNaN}).error().code == MathErrorCode::NonFiniteInput);
    CHECK(minimum(Vec{1, kNaN}).error().code == MathErrorCode::NonFiniteInput);
    CHECK(range(Vec{}).error().code == MathErrorCode::EmptyInput);
    CHECK(*maximum(Vec{1, kInf}) == kInf); // Inf 는 순서가 있다
}

TEST_CASE("Dispersion: variance, standard deviation, standard error") {
    const Vec x{2, 4, 4, 4, 5, 5, 7, 9};
    CHECK(*variance(x, VarianceKind::Population) == 4.0);
    CHECK(*variance(x) == doctest::Approx(32.0 / 7.0));
    CHECK(*standardDeviation(x, VarianceKind::Population) == 2.0);
    CHECK(*standardError(x) == doctest::Approx(std::sqrt(32.0 / 7.0) / std::sqrt(8.0)));
    CHECK(variance(Vec{1}).error().code == MathErrorCode::InsufficientData);
    CHECK(*variance(Vec{1}, VarianceKind::Population) == 0.0);
    CHECK(variance(Vec{}).error().code == MathErrorCode::EmptyInput);
    CHECK(standardError(Vec{1}).error().code == MathErrorCode::InsufficientData);
}

TEST_CASE("Dispersion: two-pass variance survives a large offset") {
    // 1e9 + {4, 7, 13, 16}: 교과서 1-패스 공식은 상쇄로 망가진다. 참값 (표본) = 30
    const Vec x{1e9 + 4, 1e9 + 7, 1e9 + 13, 1e9 + 16};
    CHECK(*variance(x) == doctest::Approx(30.0).epsilon(1e-12));
    const std::vector<float> xf{1e4f + 4, 1e4f + 7, 1e4f + 13, 1e4f + 16};
    CHECK(*variance(xf) == doctest::Approx(30.0f).epsilon(1e-5));
}

TEST_CASE("Shape: skewness and kurtosis match reference values") {
    const Vec x{2, 8, 0, 4, 1, 9, 9, 0};
    // 참값: 유리수(fractions.Fraction)로 정확히 계산한 중심 모멘트에서 유도.
    // g1 = m3/m2^1.5, g2 = m4/m2^2 - 3, G1 = g1·sqrt(n(n-1))/(n-2),
    // G2 = ((n+1)g2 + 6)(n-1)/((n-2)(n-3))  (SciPy bias=True / bias=False 와 동일 정의)
    CHECK(*skewness(x, VarianceKind::Population) == doctest::Approx(0.2650554122698573));
    CHECK(*skewness(x) == doctest::Approx(0.33058218040797466));
    CHECK(*kurtosis(x, VarianceKind::Population) == doctest::Approx(-1.6660010752838508));
    CHECK(*kurtosis(x) == doctest::Approx(-2.098602258096087));
    CHECK(skewness(Vec{1, 2}).error().code == MathErrorCode::InsufficientData);
    CHECK(kurtosis(Vec{1, 2, 3}).error().code == MathErrorCode::InsufficientData);
    CHECK(skewness(Vec{3, 3, 3}).error().code == MathErrorCode::DomainError);
}

TEST_CASE("Transforms: z-scores, min-max normalization, moving average, removeNonFinite") {
    auto z = zScores(Vec{1, 2, 3}, VarianceKind::Population);
    REQUIRE(z);
    CHECK((*z)[0] == doctest::Approx(-std::sqrt(1.5)));
    CHECK((*z)[1] == 0.0);
    CHECK(zScores(Vec{2, 2}).error().code == MathErrorCode::DomainError);
    auto n = normalizeMinMax(Vec{10, 15, 20});
    CHECK(*n == Vec{0.0, 0.5, 1.0});
    CHECK(normalizeMinMax(Vec{1, 1}).error().code == MathErrorCode::DomainError);
    auto ma = movingAverage(Vec{1, 2, 3, 4, 5}, 3);
    CHECK(*ma == Vec{2, 3, 4});
    CHECK(movingAverage(Vec{1, 2}, 3).error().code == MathErrorCode::InvalidArgument);
    CHECK(movingAverage(Vec{1, 2}, 0).error().code == MathErrorCode::InvalidArgument);
    CHECK(removeNonFinite(Vec{1, kNaN, 2, kInf, -kInf, 3}) == Vec{1, 2, 3});
}

TEST_CASE("Correlation: covariance, Pearson, Spearman, ranks") {
    const Vec x{1, 2, 3, 4, 5};
    const Vec y{2, 4, 6, 8, 10};
    CHECK(*covariance(x, y) == 5.0);
    CHECK(*covariance(x, y, VarianceKind::Population) == 4.0);
    CHECK(*pearson(x, y) == doctest::Approx(1.0));
    CHECK(*pearson(x, Vec{5, 4, 3, 2, 1}) == doctest::Approx(-1.0));
    CHECK(*spearman(x, Vec{1, 4, 9, 16, 25}) == doctest::Approx(1.0)); // 단조 → 1
    CHECK(*ranks(Vec{10, 20, 20, 30}) == Vec{1, 2.5, 2.5, 4});
    CHECK(pearson(x, Vec{1, 1, 1, 1, 1}).error().code == MathErrorCode::DomainError);
    CHECK(pearson(x, Vec{1, 2}).error().code == MathErrorCode::DimensionMismatch);
    CHECK(spearman(x, Vec{1, kNaN, 3, 4, 5}).error().code == MathErrorCode::NonFiniteInput);
    CHECK(covariance(Vec{1}, Vec{1}).error().code == MathErrorCode::InsufficientData);
}

TEST_CASE("Correlation: covariance and correlation matrices from any storage order") {
    // 관측 4 개 · 변수 3 개 (행 우선)
    const std::array<double, 12> data{1, 2, 0,
                                      2, 4, 1,
                                      3, 6, 0,
                                      4, 8, 1};
    auto cov = covarianceMatrix(MatrixView<const double>::rowMajor(data.data(), 4, 3));
    REQUIRE(cov);
    CHECK((*cov)(0, 0) == doctest::Approx(5.0 / 3.0));
    CHECK((*cov)(0, 1) == doctest::Approx(10.0 / 3.0));
    CHECK((*cov)(1, 0) == (*cov)(0, 1));
    // 같은 데이터를 열 우선으로
    const std::array<double, 12> colMajor{1, 2, 3, 4, 2, 4, 6, 8, 0, 1, 0, 1};
    auto cov2 = covarianceMatrix(MatrixView<const double>::columnMajor(colMajor.data(), 4, 3));
    CHECK(*cov2 == *cov);
    auto cor = correlationMatrix(MatrixView<const double>::rowMajor(data.data(), 4, 3));
    REQUIRE(cor);
    CHECK((*cor)(0, 1) == doctest::Approx(1.0));
    CHECK((*cor)(2, 2) == 1.0);
    const std::array<double, 6> constant{1, 5, 2, 5, 3, 5};
    CHECK(correlationMatrix(MatrixView<const double>::rowMajor(constant.data(), 3, 2)).error().code == MathErrorCode::DomainError);
    CHECK(covarianceMatrix(MatrixView<const double>::rowMajor(data.data(), 1, 3)).error().code == MathErrorCode::InsufficientData);
}

TEST_CASE("Histogram: fixed and automatic ranges") {
    auto h = histogram(Vec{0.0, 0.1, 0.5, 0.99, 1.0, -1.0, 2.0, kNaN}, 2, 0.0, 1.0);
    REQUIRE(h);
    CHECK(h->counts == std::vector<std::size_t>{2, 3}); // 1.0 은 마지막 구간
    CHECK(h->below == 1);
    CHECK(h->above == 1);
    CHECK(h->nonFinite == 1);
    CHECK(h->total() == 5);
    CHECK(h->binWidth() == 0.5);
    CHECK(h->binLower(1) == 0.5);
    CHECK(h->binUpper(1) == 1.0);
    auto a = histogram(Vec{1, 2, 3, 4}, 3);
    REQUIRE(a);
    CHECK(a->lower == 1.0);
    CHECK(a->upper == 4.0);
    CHECK(a->total() == 4);
    auto same = histogram(Vec{5, 5}, 4);
    CHECK(same->lower == 4.5);
    CHECK(histogram(Vec{1}, 0, 0.0, 1.0).error().code == MathErrorCode::InvalidArgument);
    CHECK(histogram(Vec{1}, 2, 1.0, 1.0).error().code == MathErrorCode::InvalidArgument);
    CHECK(histogram(Vec{kNaN}, 2).error().code == MathErrorCode::EmptyInput);
}

TEST_CASE("RunningStatistics: matches batch statistics and merges") {
    const Vec x{2, 8, 0, 4, 1, 9, 9, 0};
    RunningStatistics<double> all;
    RunningStatistics<double> left;
    RunningStatistics<double> right;
    for (std::size_t i = 0; i < x.size(); ++i) {
        all.add(x[i]);
        (i < 3 ? left : right).add(x[i]);
    }
    CHECK(all.count() == 8);
    CHECK(all.mean() == doctest::Approx(*mean(x)));
    CHECK(*all.variance() == doctest::Approx(*variance(x)));
    CHECK(*all.skewness() == doctest::Approx(*skewness(x)));
    CHECK(*all.kurtosis() == doctest::Approx(*kurtosis(x)));
    CHECK(*all.kurtosis(VarianceKind::Population) == doctest::Approx(*kurtosis(x, VarianceKind::Population)));
    CHECK(all.min() == 0.0);
    CHECK(all.max() == 9.0);
    left.merge(right);
    CHECK(left.count() == 8);
    CHECK(left.mean() == doctest::Approx(all.mean()));
    CHECK(*left.variance() == doctest::Approx(*all.variance()));
    CHECK(*left.skewness() == doctest::Approx(*all.skewness()));
    CHECK(*left.kurtosis() == doctest::Approx(*all.kurtosis()));
    RunningStatistics<double> empty;
    CHECK(std::isnan(empty.mean()));
    CHECK(empty.variance().error().code == MathErrorCode::EmptyInput);
    empty.merge(all);
    CHECK(empty.count() == 8);
    RunningStatistics<double> one;
    one.add(3.0);
    CHECK(one.variance().error().code == MathErrorCode::InsufficientData);
    CHECK(*one.variance(VarianceKind::Population) == 0.0);
    one.reset();
    CHECK(one.count() == 0);
}

TEST_CASE("Regression: simple linear least squares") {
    const Vec x{1, 2, 3, 4, 5};
    const Vec y{3, 5, 7, 9, 11};
    auto fit = linearRegression(x, y);
    REQUIRE(fit);
    CHECK(fit->slope == doctest::Approx(2.0));
    CHECK(fit->intercept == doctest::Approx(1.0));
    CHECK(fit->rSquared == doctest::Approx(1.0));
    CHECK(fit->residualStandardError == doctest::Approx(0.0));
    CHECK(fit->predict(10.0) == doctest::Approx(21.0));
    auto noisy = linearRegression(Vec{0, 1, 2, 3}, Vec{1, 3, 2, 4});
    REQUIRE(noisy);
    CHECK(noisy->slope == doctest::Approx(0.8));
    CHECK(noisy->intercept == doctest::Approx(1.3));
    CHECK(noisy->rSquared == doctest::Approx(0.64));
    CHECK(linearRegression(Vec{1, 1, 1}, Vec{1, 2, 3}).error().code == MathErrorCode::DomainError);
    CHECK(linearRegression(Vec{1}, Vec{1}).error().code == MathErrorCode::InsufficientData);
    CHECK(std::isnan(linearRegression(Vec{1, 2}, Vec{1, 2})->residualStandardError));
}
