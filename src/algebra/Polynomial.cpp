#include <mathoryta/algebra/Polynomial.hpp>

#include <algorithm>
#include <cmath>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <StandardReal T>
Polynomial<T> Polynomial<T>::fromRoots(std::span<const T> roots) {
    Polynomial p = constant(T(1));
    for (const T r : roots) {
        p = multiply(p, linearFactor(r));
    }
    return p;
}

template <StandardReal T>
T Polynomial<T>::evaluate(T x) const noexcept {
    T acc = T(0);
    for (std::size_t i = m_coefficients.size(); i-- > 0;) {
        acc = acc * x + m_coefficients[i];
    }
    return acc;
}

template <StandardReal T>
std::pair<T, T> Polynomial<T>::evaluateWithDerivative(T x) const noexcept {
    T p = T(0);
    T dp = T(0);
    for (std::size_t i = m_coefficients.size(); i-- > 0;) {
        dp = dp * x + p;
        p = p * x + m_coefficients[i];
    }
    return {p, dp};
}

template <StandardReal T>
Polynomial<T> Polynomial<T>::derivative() const {
    if (m_coefficients.size() <= 1) {
        return {};
    }
    std::vector<T> d(m_coefficients.size() - 1);
    for (std::size_t i = 1; i < m_coefficients.size(); ++i) {
        d[i - 1] = m_coefficients[i] * static_cast<T>(i);
    }
    return Polynomial(std::move(d));
}

template <StandardReal T>
Polynomial<T> Polynomial<T>::integral(T constantTerm) const {
    std::vector<T> r(m_coefficients.size() + 1);
    r[0] = constantTerm;
    for (std::size_t i = 0; i < m_coefficients.size(); ++i) {
        r[i + 1] = m_coefficients[i] / static_cast<T>(i + 1);
    }
    return Polynomial(std::move(r));
}

template <StandardReal T>
T Polynomial<T>::definiteIntegral(T a, T b) const {
    const Polynomial anti = integral(T(0));
    return anti.evaluate(b) - anti.evaluate(a);
}

template <StandardReal T>
Polynomial<T> Polynomial<T>::trimmed(T tolerance) const {
    std::vector<T> c = m_coefficients;
    while (!c.empty() && std::abs(c.back()) <= tolerance) {
        c.pop_back();
    }
    return Polynomial(std::move(c));
}

template <StandardReal T>
MathResult<RealRoots<T>> Polynomial<T>::realRoots() const noexcept {
    switch (degree()) {
    case -1: return makeMathError(MathErrorCode::DomainError, "realRoots: every x is a root of the zero polynomial");
    case 0: return RealRoots<T>{};
    case 1: return solveLinear(m_coefficients[1], m_coefficients[0]);
    case 2: return solveQuadratic(m_coefficients[2], m_coefficients[1], m_coefficients[0]);
    case 3: return solveCubic(m_coefficients[3], m_coefficients[2], m_coefficients[1], m_coefficients[0]);
    default: return makeMathError(MathErrorCode::Unsupported, "realRoots: degree > 3 needs eigenvalues (planned v0.2)");
    }
}

template <StandardReal T>
Polynomial<T>& Polynomial<T>::operator+=(const Polynomial& o) {
    if (o.m_coefficients.size() > m_coefficients.size()) {
        m_coefficients.resize(o.m_coefficients.size(), T(0));
    }
    for (std::size_t i = 0; i < o.m_coefficients.size(); ++i) {
        m_coefficients[i] += o.m_coefficients[i];
    }
    trimExactZeros();
    return *this;
}

template <StandardReal T>
Polynomial<T>& Polynomial<T>::operator-=(const Polynomial& o) {
    if (o.m_coefficients.size() > m_coefficients.size()) {
        m_coefficients.resize(o.m_coefficients.size(), T(0));
    }
    for (std::size_t i = 0; i < o.m_coefficients.size(); ++i) {
        m_coefficients[i] -= o.m_coefficients[i];
    }
    trimExactZeros();
    return *this;
}

template <StandardReal T>
T Polynomial<T>::coefficient(std::size_t i) const noexcept {
    return i < m_coefficients.size() ? m_coefficients[i] : T(0);
}

template <StandardReal T>
Polynomial<T>& Polynomial<T>::operator*=(T s) {
    for (auto& c : m_coefficients) {
        c *= s;
    }
    trimExactZeros();
    return *this;
}

template <StandardReal T>
Polynomial<T> Polynomial<T>::multiply(const Polynomial& a, const Polynomial& b) {
    if (a.isZero() || b.isZero()) {
        return {};
    }
    std::vector<T> r(a.m_coefficients.size() + b.m_coefficients.size() - 1, T(0));
    for (std::size_t i = 0; i < a.m_coefficients.size(); ++i) {
        for (std::size_t j = 0; j < b.m_coefficients.size(); ++j) {
            r[i + j] += a.m_coefficients[i] * b.m_coefficients[j];
        }
    }
    return Polynomial(std::move(r));
}

template <StandardReal T>
MathResult<PolynomialDivision<T>> divide(const Polynomial<T>& numerator, const Polynomial<T>& denominator) {
    if (denominator.isZero()) {
        return makeMathError(MathErrorCode::DivisionByZero, "divide: zero polynomial denominator");
    }
    const int nd = numerator.degree();
    const int dd = denominator.degree();
    if (nd < dd) {
        return PolynomialDivision<T>{Polynomial<T>{}, numerator};
    }
    std::vector<T> rem(numerator.coefficients().begin(), numerator.coefficients().end());
    const auto den = denominator.coefficients();
    const T lead = denominator.leading();
    const std::size_t dn = static_cast<std::size_t>(dd);
    std::vector<T> quot(static_cast<std::size_t>(nd - dd) + 1, T(0));
    for (std::size_t k = quot.size(); k-- > 0;) {
        const T coef = rem[k + dn] / lead;
        quot[k] = coef;
        for (std::size_t j = 0; j < dn; ++j) {
            rem[k + j] -= coef * den[j];
        }
        rem[k + dn] = T(0); // 정의상 정확히 소거된다
    }
    rem.resize(dn);
    return PolynomialDivision<T>{Polynomial<T>(std::move(quot)), Polynomial<T>(std::move(rem))};
}

template class Polynomial<float>;
template class Polynomial<double>;
template class Polynomial<long double>;
template MathResult<PolynomialDivision<float>> divide<float>(const Polynomial<float>&, const Polynomial<float>&);
template MathResult<PolynomialDivision<double>> divide<double>(const Polynomial<double>&, const Polynomial<double>&);
template MathResult<PolynomialDivision<long double>> divide<long double>(const Polynomial<long double>&,
                                                                         const Polynomial<long double>&);

} // namespace mathoryta
