// Base 모듈 단위 시험 (Mathoryta::Base 만 링크).
#include <doctest/doctest.h>

#include <cmath>
#include <limits>
#include <numeric>
#include <vector>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/base/MathVersion.hpp>
#include <mathoryta/base/NumericTraits.hpp>
#include <mathoryta/base/Policy.hpp>
#include <mathoryta/base/Summation.hpp>

using namespace mathoryta;

TEST_CASE("Version: linked library matches the headers") {
    const MathVersion v = version();
    CHECK(v.major == MATHORYTA_VERSION_MAJOR);
    CHECK(v.minor == MATHORYTA_VERSION_MINOR);
    CHECK(v.patch == MATHORYTA_VERSION_PATCH);
    CHECK(v.string == MATHORYTA_VERSION_STRING);
    CHECK(isAbiCompatible(v));
    CHECK(v.axiontelaVersion == MATHORYTA_AXIONTELA_VERSION_STRING);
    CHECK(v.deterministicBuild == (MATHORYTA_DETERMINISTIC_BUILD != 0));
}

TEST_CASE("MathError: names, describe and Axiontela conversion") {
    CHECK(errorCodeName(MathErrorCode::SingularMatrix) == "SingularMatrix");
    CHECK(errorCodeName(static_cast<MathErrorCode>(9999)) == "Unknown");
    for (u32 c = 1; c <= static_cast<u32>(kLastMathErrorCode); ++c) {
        CHECK(errorCodeName(static_cast<MathErrorCode>(c)) != "Unknown");
    }
    const MathError e{MathErrorCode::DimensionMismatch, "rows differ"};
    CHECK(describe(e) == "DimensionMismatch: rows differ");
    CHECK(describe(MathError{MathErrorCode::EmptyInput, ""}) == "EmptyInput");

    const axiontela::Error ae = toAxiontelaError(e);
    CHECK(ae.code == axiontela::ErrorCode::InvalidArgument);
    CHECK(ae.message == "DimensionMismatch: rows differ");
    CHECK(toAxiontelaError(MathError{MathErrorCode::Unsupported, ""}).code == axiontela::ErrorCode::Unsupported);
    CHECK(toAxiontelaError(MathError{MathErrorCode::Overflow, ""}).code == axiontela::ErrorCode::OutOfRange);

    MathResult<int> ok = 5;
    auto r = toAxiontelaResult(ok);
    REQUIRE(r.has_value());
    CHECK(*r == 5);
    MathResult<int> bad = makeMathError(MathErrorCode::DomainError, "x");
    CHECK_FALSE(toAxiontelaResult(bad).has_value());
}

TEST_CASE("NumericTraits: epsilon and integer traits") {
    CHECK(NumericTraits<double>::epsilon() == std::numeric_limits<double>::epsilon());
    CHECK(NumericTraits<int>::epsilon() == 0);
    CHECK(NumericTraits<float>::isReal);
    CHECK(NumericTraits<long>::isInteger);
    static_assert(Real<long double>);
    static_assert(StandardReal<float> && !StandardReal<int>);
    static_assert(Integer<unsigned char> && !Integer<bool>);
}

TEST_CASE("Tolerance: approxEqual handles absolute, relative, NaN and Inf") {
    CHECK(approxEqual(1.0, 1.0 + 1e-14));
    CHECK_FALSE(approxEqual(1.0, 1.0 + 1e-9));
    CHECK(approxEqual(1e20, 1e20 * (1.0 + 1e-14)));
    CHECK(approxEqual(0.0, 1e-14));
    CHECK_FALSE(approxEqual(0.0, 1e-14, Tolerance<double>::exact()));
    CHECK(approxEqual(0.1, 0.1000001, Tolerance<double>::of(1e-6, 0.0)));
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    CHECK_FALSE(approxEqual(nan, nan));
    CHECK(approxEqual(inf, inf));
    CHECK_FALSE(approxEqual(inf, -inf));
    CHECK_FALSE(approxEqual(inf, 1e308));
    CHECK(approxEqual(1.0f, 1.0f + 1e-5f));
}

TEST_CASE("ulpDistance: adjacent floats and sign crossing") {
    CHECK(ulpDistance(1.0, 1.0) == 0);
    CHECK(ulpDistance(1.0, std::nextafter(1.0, 2.0)) == 1);
    CHECK(ulpDistance(0.0, -0.0) == 0);
    CHECK(ulpDistance(1.0f, std::nextafter(std::nextafter(1.0f, 2.0f), 2.0f)) == 2);
    const float tiny = std::numeric_limits<float>::denorm_min();
    CHECK(ulpDistance(-tiny, tiny) == 2);
    CHECK(ulpDistance(std::numeric_limits<double>::quiet_NaN(), 1.0) == std::numeric_limits<std::uint64_t>::max());
    CHECK(ulpDistance(-std::numeric_limits<double>::max(), std::numeric_limits<double>::max()) > (std::uint64_t{1} << 62));
}

TEST_CASE("Summation: policies agree on exact data and differ in error on hard data") {
    std::vector<double> ints(1000);
    std::iota(ints.begin(), ints.end(), 1.0);
    const std::span<const double> s(ints);
    CHECK(sum(s, PrecisionPolicy::Fast) == 500500.0);
    CHECK(sum(s, PrecisionPolicy::Balanced) == 500500.0);
    CHECK(sum(s, PrecisionPolicy::Accurate) == 500500.0);

    // 1 + 1e-16 · n: 순서대로 더하면 작은 값이 모두 사라진다
    std::vector<double> hard(10001, 1e-16);
    hard[0] = 1.0;
    const double exact = 1.0 + 1e-16 * 10000.0;
    CHECK(sum(std::span<const double>(hard), PrecisionPolicy::Fast) == 1.0);
    CHECK(std::abs(sum(std::span<const double>(hard), PrecisionPolicy::Accurate) - exact) <= 2.3e-16);

    // float 16384 개: 순서 합 > 쌍별 합 > 보상 합 순으로 오차가 줄어든다
    std::vector<float> fl(1 << 14, 0.1f);
    const double ref = static_cast<double>(0.1f) * double(1 << 14);
    const double fast = static_cast<double>(sum(std::span<const float>(fl), PrecisionPolicy::Fast));
    const double pair = static_cast<double>(sum(std::span<const float>(fl), PrecisionPolicy::Balanced));
    const double acc = static_cast<double>(sum(std::span<const float>(fl), PrecisionPolicy::Accurate));
    CHECK(std::abs(pair - ref) < std::abs(fast - ref));
    CHECK(std::abs(acc - ref) <= std::abs(pair - ref));
    CHECK(std::abs(acc - ref) / ref < 1e-7);

    // double 백만 개: 보상 합은 정확한 반올림에 가깝다
    std::vector<double> dl(1 << 20, 0.1);
    const long double dref = 0.1L * static_cast<long double>(1 << 20);
    const double dacc = sum(std::span<const double>(dl), PrecisionPolicy::Accurate);
    const double dfast = sum(std::span<const double>(dl), PrecisionPolicy::Fast);
    CHECK(std::abs(static_cast<long double>(dacc) - dref) < std::abs(static_cast<long double>(dfast) - dref));
    CHECK(static_cast<double>(std::abs(static_cast<long double>(dacc) - dref) / dref) < 1e-15);

    CHECK(sum(std::span<const int>(std::vector<int>{1, 2, 3})) == 6);
    CHECK(sum(std::span<const double>{}) == 0.0);
}

TEST_CASE("Summation: NaN and Inf propagate") {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    std::vector<double> a{1.0, nan, 2.0};
    std::vector<double> b{1.0, inf, 2.0};
    for (auto p : {PrecisionPolicy::Fast, PrecisionPolicy::Balanced, PrecisionPolicy::Accurate}) {
        CHECK(std::isnan(sum(std::span<const double>(a), p)));
    }
    CHECK(std::isinf(sum(std::span<const double>(b), PrecisionPolicy::Balanced)));
}

TEST_CASE("NeumaierSum: compensates cancellation") {
    NeumaierSum<double> s;
    s.add(1.0);
    s.add(1e100);
    s.add(1.0);
    s.add(-1e100);
    CHECK(s.value() == 2.0);
}

TEST_CASE("isFinite: detects NaN and Inf") {
    std::vector<double> ok{1.0, 2.0};
    std::vector<double> bad{1.0, std::numeric_limits<double>::infinity()};
    CHECK(isFinite(std::span<const double>(ok)));
    CHECK_FALSE(isFinite(std::span<const double>(bad)));
}
