#pragma once
// 실계수 다항식 (Algebra 모듈). docs/API.md "Algebra", docs/algorithms/POLYNOMIAL_EQUATIONS.md
//
// Polynomial<T>: p(x) = c₀ + c₁x + … + cₙxⁿ — 계수는 오름차순 (coefficients()[i] = xⁱ 의 계수).
//   - 0 다항식은 계수가 비어 있다 (degree() == -1). 생성 시 끝의 0 계수 (최고차항 0) 를 정확히 0 일 때만 잘라낸다.
//   - evaluate: Horner (n 번 곱셈 · n 번 덧셈, 오차 한계 ≈ 2n ε Σ|cᵢ||x|ⁱ). evaluateWithDerivative: 같은 순회로 p, p'.
//   - 산술 (+ − × · 스칼라), derivative, integral, divide (몫 · 나머지 — 다항식 장제법).
//   - realRoots: 3 차 이하만 (Equation.hpp). 4 차 이상은 Unsupported — 동반 행렬 고윳값 (v0.2) 으로 확장한다.
//   - T 는 float · double · long double (컴파일된 인스턴스). 정수 계수 다항식은 지원하지 않는다 (나눗셈이 닫혀 있지 않다).
//
// 스레드 안전: 값 타입 (std::vector 와 같다).
//
//   mathoryta::Polynomial<double> p{-1.0, 0.0, 1.0};       // x² - 1
//   double y = p(3.0);                                     // 8
//   auto roots = p.realRoots();                            // {-1, 1}
//   auto [q, r] = *mathoryta::divide(p, mathoryta::Polynomial<double>{-1.0, 1.0});  // q = x + 1, r = 0

#include <cstddef>
#include <initializer_list>
#include <span>
#include <utility>
#include <vector>

#include <mathoryta/algebra/Equation.hpp>
#include <mathoryta/base/MathError.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <StandardReal T>
class Polynomial {
public:
    using value_type = T;

    Polynomial() = default;
    // 오름차순 계수
    explicit Polynomial(std::vector<T> coefficients) : m_coefficients(std::move(coefficients)) { trimExactZeros(); }
    Polynomial(std::initializer_list<T> coefficients) : m_coefficients(coefficients) { trimExactZeros(); }
    explicit Polynomial(std::span<const T> coefficients) : m_coefficients(coefficients.begin(), coefficients.end()) {
        trimExactZeros();
    }

    [[nodiscard]] static Polynomial constant(T c) { return Polynomial({c}); }
    // x - root
    [[nodiscard]] static Polynomial linearFactor(T root) { return Polynomial({-root, T(1)}); }
    // Π (x - rᵢ)
    [[nodiscard]] static Polynomial fromRoots(std::span<const T> roots);

    // 차수. 0 다항식은 -1.
    [[nodiscard]] int degree() const noexcept { return static_cast<int>(m_coefficients.size()) - 1; }
    [[nodiscard]] bool isZero() const noexcept { return m_coefficients.empty(); }
    [[nodiscard]] std::span<const T> coefficients() const noexcept { return m_coefficients; }
    // i 차 계수 (차수보다 크면 0). 컴파일된 정의 — 인라인하면 GCC 14 -O3 가 가드된 접근에
    // 거짓 -Warray-bounds 를 낸다 (DEVELOPMENT_LOG 2026-12-17).
    [[nodiscard]] T coefficient(std::size_t i) const noexcept;
    // 최고차 계수 (0 다항식은 0)
    [[nodiscard]] T leading() const noexcept { return m_coefficients.empty() ? T(0) : m_coefficients.back(); }

    [[nodiscard]] T evaluate(T x) const noexcept;
    [[nodiscard]] T operator()(T x) const noexcept { return evaluate(x); }
    // {p(x), p'(x)}
    [[nodiscard]] std::pair<T, T> evaluateWithDerivative(T x) const noexcept;

    [[nodiscard]] Polynomial derivative() const;
    // ∫ p dx, 적분 상수 = constant
    [[nodiscard]] Polynomial integral(T constant = T(0)) const;
    // ∫ₐᵇ p dx
    [[nodiscard]] T definiteIntegral(T a, T b) const;

    // |계수| <= tolerance 인 최고차항을 잘라낸 사본
    [[nodiscard]] Polynomial trimmed(T tolerance) const;

    // 서로 다른 실근 (오름차순). 3 차 이하만, 0 다항식은 DomainError (모든 x 가 근), 4 차 이상은 Unsupported.
    [[nodiscard]] MathResult<RealRoots<T>> realRoots() const noexcept;

    Polynomial& operator+=(const Polynomial& o);
    Polynomial& operator-=(const Polynomial& o);
    Polynomial& operator*=(T s);

    [[nodiscard]] friend Polynomial operator+(Polynomial a, const Polynomial& b) { return std::move(a += b); }
    [[nodiscard]] friend Polynomial operator-(Polynomial a, const Polynomial& b) { return std::move(a -= b); }
    [[nodiscard]] friend Polynomial operator*(Polynomial a, T s) { return std::move(a *= s); }
    [[nodiscard]] friend Polynomial operator*(T s, Polynomial a) { return std::move(a *= s); }
    [[nodiscard]] friend Polynomial operator-(Polynomial a) { return std::move(a *= T(-1)); }
    // 곱 (계수의 합성곱, O(n·m))
    [[nodiscard]] friend Polynomial operator*(const Polynomial& a, const Polynomial& b) { return multiply(a, b); }

    friend bool operator==(const Polynomial& a, const Polynomial& b) noexcept { return a.m_coefficients == b.m_coefficients; }

private:
    static Polynomial multiply(const Polynomial& a, const Polynomial& b);
    void trimExactZeros() noexcept {
        while (!m_coefficients.empty() && m_coefficients.back() == T(0)) {
            m_coefficients.pop_back();
        }
    }

    std::vector<T> m_coefficients;
};

template <StandardReal T>
struct PolynomialDivision {
    Polynomial<T> quotient;
    Polynomial<T> remainder;
};

// numerator = quotient · denominator + remainder, deg(remainder) < deg(denominator).
// denominator 가 0 다항식이면 DivisionByZero. 나머지는 정확한 0 계수만 잘라낸다 (반올림 잔차는 trimmed 로).
template <StandardReal T>
[[nodiscard]] MathResult<PolynomialDivision<T>> divide(const Polynomial<T>& numerator, const Polynomial<T>& denominator);

extern template class Polynomial<float>;
extern template class Polynomial<double>;
extern template class Polynomial<long double>;

} // namespace mathoryta
