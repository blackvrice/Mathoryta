# 다항식과 1 · 2 · 3 차 방정식

구현: `include/mathoryta/algebra/Polynomial.hpp` · `Equation.hpp`, `src/algebra/Polynomial.cpp` · `Equation.cpp`.

| 항목 | 내용 |
|---|---|
| 목적 | 실계수 다항식의 평가 · 미적분 · 산술 · 나눗셈, 3 차 이하 방정식의 실근 (2 차는 복소근도) |
| 수학적 정의 | p(x) = Σ cᵢ xⁱ (오름차순 계수). 근: p(r) = 0 |
| 시간 복잡도 | 평가 O(n), 곱 O(n·m), 나눗셈 O(n·m), 방정식 O(1) |
| 공간 복잡도 | 다항식은 std::vector 계수 O(n) |
| 스레드 안전 | 값 타입 · 순수 함수 |

## 구현 방식

- **평가**: Horner. `evaluateWithDerivative` 는 같은 순회로 p 와 p′.
- **정규화**: 생성 시 끝의 계수가 *정확히* 0 일 때만 자른다 (작은 계수를 임의로 0 으로 보지 않는다). 0 다항식은 degree −1.
- **나눗셈**: 장제법, 몫 · 나머지 (나머지 차수 < 제수 차수). 0 다항식으로 나누면 `DivisionByZero`.
- **1 차**: a = 0 이면 b = 0 → `DomainError` (모든 x 가 해), 아니면 해 없음.
- **2 차**:
  1. 계수를 2 의 거듭제곱 s 로 크기 조정 (정확한 연산) — 1e±200 규모에서 b² 넘침 · 언더플로 방지.
  2. 판별식 Δ = b² − 4ac 를 `fma` 로 계산 (Kahan 방식: b² 와 4ac 가 거의 같을 때의 상쇄를 줄인다).
  3. 상쇄 없는 공식: q = −(b + sign(b)·√Δ)/2, x₁ = q/a, x₂ = c/q.
- **3 차**:
  1. 최고차 계수로 정규화 → 축약형 t³ + pt + q (x = t − b/3a).
  2. 판별에 따라 Cardano (실근 1 개, `cbrt`), 삼각 해법 (실근 3 개, `acos` · `cos`), 이중근, 삼중근 분기.
  3. 각 근에 원래 식으로 Newton 보정 2 회 — 잔차가 줄어들 때만 채택 (보정이 근을 다른 근으로 끌고 가는 것을 막는다).
  4. 오름차순 정렬 · 중복 제거 (중근은 한 번).
- **realRoots**: 차수 ≤ 3 이면 위 해법, 그 이상은 `Unsupported` (동반 행렬 고윳값 — v0.2).

## 수치 안정성 · 허용 오차

- Horner 의 오차: |p̂(x) − p(x)| ≤ γ_{2n} Σ|cᵢ||x|ⁱ.
- 근의 역방향 오차 (시험 기준, 넓히지 않음): |p(r)| ≤ 8ε Σ|cᵢ||r|ⁱ — 근 0.5 이상 떨어진 무작위 2 · 3 차식 200 개.
- 중근의 조건수는 무한대다: 삼중근의 근 오차는 ~ε^(1/3) (≈ 6e-6, double) 까지 커질 수 있다 — 시험도 이 이론값 (1e-5) 을 쓴다.
- 3 차 해법은 `cbrt` · `acos` 를 쓰므로 플랫폼 간 비트 동일을 보장하지 않는다 (2 차는 √ 만 — 결정론 빌드에서 비트 동일, NUMERICS.md 6 장).

## 제한 사항

- 4 차 이상의 근, 복소 계수, 정수 계수 다항식 (나눗셈이 닫혀 있지 않다), 유리 함수, 연립 방정식 (선형은 LinearAlgebra `solve`) — ROADMAP.
- 근이 매우 가까운 (조건수가 큰) 3 차식은 이론적 한계만큼 오차가 있다.

## 검증

| 성질 | 시험 |
|---|---|
| 평가 · 미적분 · 산술 · 나눗셈 · fromRoots 정확값 | `tests/unit/test_algebra.cpp` |
| 상쇄 (x² − 1e8x + 1 의 작은 근), 판별식 경계 | unit test_algebra |
| 무작위 2 · 3 차식 근의 역방향 오차 · 근 개수 | accuracy "Polynomial roots" |
| 1e±200 계수, 퇴화 (a = 0), 삼중근 | stress "Polynomial and equation edge cases" |
| 정확한 근 고정 · 결정론 해시 (평가 · 2 차) | regression |

## 참고

- W. Kahan, "On the Cost of Floating-Point Computation Without Extra-Precise Arithmetic", 2004 (판별식).
- W. H. Press et al., *Numerical Recipes*, 3rd ed., 5.6 절 (2 · 3 차 방정식).
- N. J. Higham 2002, 5 장 (Horner).
