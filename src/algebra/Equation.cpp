#include <mathoryta/algebra/Equation.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

namespace {

template <class T>
bool finite3(T a, T b, T c) noexcept {
    return std::isfinite(a) && std::isfinite(b) && std::isfinite(c);
}

// 정렬 후 정확히 같은 값을 하나로
template <class T>
void sortUnique(RealRoots<T>& r) noexcept {
    std::sort(r.values.begin(), r.values.begin() + static_cast<std::ptrdiff_t>(r.count));
    std::size_t w = 0;
    for (std::size_t i = 0; i < r.count; ++i) {
        if (w == 0 || r.values[i] != r.values[w - 1]) {
            r.values[w++] = r.values[i];
        }
    }
    r.count = w;
}

// b² - 4ac 를 fma 로 (Kahan): 두 곱의 반올림 오차를 되살려 상쇄 오차를 줄인다
template <class T>
T discriminant(T a, T b, T c) noexcept {
    const T p = b * b;
    const T dp = std::fma(b, b, -p);
    const T q = T(4) * a * c;
    const T dq = std::fma(T(4) * a, c, -q);
    return (p - q) + (dp - dq);
}

// 2 의 거듭제곱으로 크기를 맞춘다 (정확한 변환 — 근은 바뀌지 않는다). 넘침 · 언더플로 방지.
template <class T>
void scaleCoefficients(T& a, T& b, T& c) noexcept {
    const T m = std::max({std::abs(a), std::abs(b), std::abs(c)});
    if (m == T(0) || !std::isfinite(m)) {
        return;
    }
    const int e = std::ilogb(m);
    a = std::ldexp(a, -e);
    b = std::ldexp(b, -e);
    c = std::ldexp(c, -e);
}

template <class T>
void appendQuadraticRoots(T a, T b, T c, RealRoots<T>& out) noexcept {
    // a ≠ 0, 계수는 유한
    scaleCoefficients(a, b, c);
    const T disc = discriminant(a, b, c);
    if (disc < T(0)) {
        return;
    }
    if (disc == T(0)) {
        out.values[out.count++] = -b / (T(2) * a);
        return;
    }
    const T sq = std::sqrt(disc);
    const T q = -(b + std::copysign(sq, b)) / T(2);
    out.values[out.count++] = q / a;
    out.values[out.count++] = c / q;
}

template <class T>
T cubicValue(T x, T A, T B, T C) noexcept {
    return ((x + A) * x + B) * x + C;
}

template <class T>
T polish(T x, T A, T B, T C) noexcept {
    for (int it = 0; it < 2; ++it) {
        const T f = cubicValue(x, A, B, C);
        const T df = (T(3) * x + T(2) * A) * x + B;
        if (f == T(0) || df == T(0) || !std::isfinite(df)) {
            break;
        }
        const T next = x - f / df;
        if (!(std::abs(cubicValue(next, A, B, C)) < std::abs(f))) {
            break;
        }
        x = next;
    }
    return x;
}

} // namespace

template <StandardReal T>
MathResult<RealRoots<T>> solveLinear(T a, T b) noexcept {
    if (!std::isfinite(a) || !std::isfinite(b)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "solveLinear: non-finite coefficient");
    }
    RealRoots<T> r;
    if (a == T(0)) {
        if (b == T(0)) {
            return makeMathError(MathErrorCode::DomainError, "solveLinear: 0 = 0 has infinitely many solutions");
        }
        return r;
    }
    r.values[0] = -b / a;
    r.count = 1;
    return r;
}

template <StandardReal T>
MathResult<RealRoots<T>> solveQuadratic(T a, T b, T c) noexcept {
    if (!finite3(a, b, c)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "solveQuadratic: non-finite coefficient");
    }
    if (a == T(0)) {
        return solveLinear(b, c);
    }
    RealRoots<T> r;
    appendQuadraticRoots(a, b, c, r);
    sortUnique(r);
    return r;
}

template <StandardReal T>
MathResult<std::array<std::complex<T>, 2>> solveQuadraticComplex(T a, T b, T c) noexcept {
    if (!finite3(a, b, c)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "solveQuadraticComplex: non-finite coefficient");
    }
    if (a == T(0)) {
        return makeMathError(MathErrorCode::InvalidArgument, "solveQuadraticComplex: leading coefficient is zero");
    }
    scaleCoefficients(a, b, c);
    const T disc = discriminant(a, b, c);
    if (disc >= T(0)) {
        const T sq = std::sqrt(disc);
        if (disc == T(0)) {
            const T x = -b / (T(2) * a);
            return std::array<std::complex<T>, 2>{std::complex<T>(x, T(0)), std::complex<T>(x, T(0))};
        }
        const T q = -(b + std::copysign(sq, b)) / T(2);
        T x1 = q / a;
        T x2 = c / q;
        if (x2 < x1) {
            std::swap(x1, x2);
        }
        return std::array<std::complex<T>, 2>{std::complex<T>(x1, T(0)), std::complex<T>(x2, T(0))};
    }
    const T re = -b / (T(2) * a);
    const T im = std::sqrt(-disc) / (T(2) * std::abs(a));
    return std::array<std::complex<T>, 2>{std::complex<T>(re, -im), std::complex<T>(re, im)};
}

template <StandardReal T>
MathResult<RealRoots<T>> solveCubic(T a, T b, T c, T d) noexcept {
    if (!finite3(a, b, c) || !std::isfinite(d)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "solveCubic: non-finite coefficient");
    }
    if (a == T(0)) {
        return solveQuadratic(b, c, d);
    }
    const T A = b / a;
    const T B = c / a;
    const T C = d / a;
    if (!finite3(A, B, C)) {
        return makeMathError(MathErrorCode::Overflow, "solveCubic: normalized coefficients overflow");
    }
    RealRoots<T> r;
    if (C == T(0)) {
        // x (x² + A x + B) = 0 — 정확히 분리된다
        r.values[r.count++] = T(0);
        appendQuadraticRoots(T(1), A, B, r);
        sortUnique(r);
        return r;
    }

    constexpr T eps = std::numeric_limits<T>::epsilon();
    const T shift = A / T(3);
    const T p = B - A * shift;                                   // B - A²/3
    const T q = (T(2) * A * A * A) / T(27) - (A * B) / T(3) + C;  // 2A³/27 - AB/3 + C
    const T scaleP = std::max(std::abs(B), std::abs(A * shift));
    const T scaleQ = std::max({std::abs(T(2) * A * A * A / T(27)), std::abs(A * B / T(3)), std::abs(C)});

    const T halfQ = q / T(2);
    const T thirdP = p / T(3);
    const T disc = halfQ * halfQ + thirdP * thirdP * thirdP;
    const T discTol = T(64) * eps * std::max(halfQ * halfQ, std::abs(thirdP * thirdP * thirdP));

    if (std::abs(p) <= T(16) * eps * scaleP && std::abs(q) <= T(16) * eps * scaleQ) {
        r.values[r.count++] = -shift; // 삼중근
    } else if (disc > discTol) {
        // 실근 하나 (Cardano, 상쇄 없는 형태)
        const T sq = std::sqrt(disc);
        const T u = std::cbrt(-halfQ - std::copysign(sq, halfQ));
        const T v = u != T(0) ? -thirdP / u : T(0);
        r.values[r.count++] = (u + v) - shift;
    } else if (disc < -discTol) {
        // 서로 다른 실근 셋 (삼각 해법)
        const T m = std::sqrt(-thirdP);
        T arg = -halfQ / (m * m * m);
        arg = std::clamp(arg, T(-1), T(1));
        const T phi = std::acos(arg);
        constexpr T twoPi = T(2) * std::numbers::pi_v<T>;
        for (int k = 0; k < 3; ++k) {
            r.values[r.count++] = T(2) * m * std::cos((phi - twoPi * static_cast<T>(k)) / T(3)) - shift;
        }
    } else {
        // 판별식 ≈ 0: 단근 + 중근
        r.values[r.count++] = T(3) * q / p - shift;
        r.values[r.count++] = -T(3) * q / (T(2) * p) - shift;
    }
    for (std::size_t i = 0; i < r.count; ++i) {
        r.values[i] = polish(r.values[i], A, B, C);
    }
    sortUnique(r);
    return r;
}

#define MATHORYTA_ALGEBRA_INSTANTIATE_EQUATION(T)                                                    \
    template MathResult<RealRoots<T>> solveLinear<T>(T, T) noexcept;                                 \
    template MathResult<RealRoots<T>> solveQuadratic<T>(T, T, T) noexcept;                           \
    template MathResult<std::array<std::complex<T>, 2>> solveQuadraticComplex<T>(T, T, T) noexcept;  \
    template MathResult<RealRoots<T>> solveCubic<T>(T, T, T, T) noexcept;
MATHORYTA_ALGEBRA_INSTANTIATE_EQUATION(float)
MATHORYTA_ALGEBRA_INSTANTIATE_EQUATION(double)
MATHORYTA_ALGEBRA_INSTANTIATE_EQUATION(long double)
#undef MATHORYTA_ALGEBRA_INSTANTIATE_EQUATION

} // namespace mathoryta
