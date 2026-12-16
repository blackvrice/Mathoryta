# 가우스 소거 — 행렬식 · 역행렬 · 선형계 · 계수 · 조건수

구현: `include/mathoryta/linalg/Elimination.hpp` (공개 API · `detail::luInPlace` · `luSolveInPlace` · `rankInPlace`), 인스턴스: `src/linalg/Elimination.cpp`.

| 항목 | 내용 |
|---|---|
| 목적 | det(A), A⁻¹, AX = B 풀이, rank(A), κ₁(A) · κ∞(A) |
| 수학적 정의 | PA = LU (L 단위 하삼각, U 상삼각, P 행 순열). det A = (−1)^s Π uᵢᵢ. AX = B ⇔ LUX = PB |
| 시간 복잡도 | LU (2/3)n³, 해 하나 추가 2n², 역행렬 2n³, 계수 O(mn·min(m,n)) |
| 공간 복잡도 | DynamicMatrix: 입력 사본 O(n²) + 피벗 O(n). FixedMatrix: 스택 (할당 없음) |
| 스레드 안전 | 순수 함수 (입력을 복사해 소거한다) |

## 구현 방식

- **부분 피벗** (열마다 |a| 최대 행을 피벗으로, 같으면 앞 행 — 결정론): Doolittle 순서, 행 교환은 원소를 실제로 바꾼다.
- **FixedMatrix N ≤ 3 행렬식**: 닫힌 식 (사러스 · 여인수). 정수 입력이면 정확. N ≥ 4 는 스택 LU.
- **역행렬**: LU 한 번 후 단위 행렬의 각 열로 전진 · 후진 대입.
- **계수**: 완전 피벗 소거. 기본 허용치 `max(m, n) · ε · max|aᵢⱼ|` (MATLAB `rank` 와 같은 규모 — 다만 SVD 가 아니라 소거라 덜 견고하다), 사용자 허용치 가능.
- **조건수**: ‖A‖ · ‖A⁻¹‖ 를 실제 역행렬로 계산 (추정치가 아니다, O(n³)). 특이하면 +∞.

### 특이 행렬 정책 (LAPACK `getrf` 와 같음)

- 피벗이 **정확히 0** 일 때만 `SingularMatrix`. 거의 특이한 행렬은 성공하며 결과의 상대 오차는 대략 κ(A)·ε — 호출자가 `conditionNumber` 로 확인한다.
- `EliminationOptions{.pivotTolerance = τ}`: |피벗| ≤ τ 를 특이로 본다 (절대값 — 행렬 규모에 맞춰 호출자가 정한다).
- 행렬식은 특이 판정을 하지 않는다 (피벗 0 이면 0).
- NaN · Inf 입력: `inverse` · `solve` 는 `NonFiniteInput`, `determinant` · `rank` 는 전파.

## 수치 안정성 · 허용 오차

- 부분 피벗 LU 는 역방향 안정: (A + ΔA)x̂ = b, ‖ΔA‖∞ ≤ c·n·ε·ρ·‖A‖∞ (ρ: 성장 인자, 최악 2^(n−1) 이지만 실제로는 작다).
- 전방 오차: ‖x̂ − x‖/‖x‖ ≲ κ(A)·(역방향 오차).
- 시험의 한계 (넓히지 않은 값): 역방향 오차 η ≤ 4nε (무작위 행렬, n ≤ 120), 역행렬 잔차 ‖AX − I‖₁ /(‖A‖₁‖X‖₁) ≤ 4nε, Hilbert 행렬 역행렬 전방 오차 ≤ 4nε·κ₁ (κ₁ 는 닫힌 식 역행렬로 정확히 계산).

## 제한 사항

- 공개 분해 형식 (LU · QR · Cholesky · LDLᵀ) 은 v0.2. `detail::lu*` 가 그 바탕이다.
- 큰 행렬의 행렬식은 넘치거나 언더플로할 수 있다 — 로그 행렬식 · 부호 분리는 v0.2.
- 성장 인자가 큰 병적 행렬 (Wilkinson 예제) 에서는 완전 피벗이나 QR 이 필요하다 — v0.2 의 QR 로 대응.
- 블록 LU · 병렬화 없음.

## 검증

| 성질 | 시험 |
|---|---|
| 역방향 오차 O(nε) (n = 2..120, 일반 무작위 행렬) | accuracy "solve: normwise backward error" |
| 역행렬 잔차 | accuracy "inverse: residual" |
| det(AB) = det A · det B, 삼각 행렬 det = Π 대각 | accuracy "determinant: multiplicativity" |
| Hilbert 4·6·8·10 (κ 최대 ≈ 10¹³): 오차가 κε 를 따름, 조건수 | accuracy "Hilbert matrices" |
| 정수 행렬식 · 정확한 해 · 계수 | regression "Frozen exact results" |
| 특이 · 거의 특이 · 영행렬 · NaN · 1e±150 스케일 | stress "Singular…", "Badly scaled…", "Non-finite…" |
| 결정론 빌드 해시 (inverse · det · solve) | regression "Frozen bit patterns" |
| 단위 시험 (닫힌 식 · 피벗 · 허용치 · Fixed/Dynamic 일치) | `tests/unit/test_linalg_elimination.cpp` |

## 참고

- G. H. Golub, C. F. Van Loan, *Matrix Computations*, 4th ed., 2013, 3 장.
- N. J. Higham 2002, 9 장 (LU), 14 장 (역행렬).
- LAPACK `dgetrf` · `dgetrs` · `dgetri` (특이 판정 규약).
- Hilbert 역행렬 닫힌 식: M.-D. Choi, "Tricks or Treats with the Hilbert Matrix", Amer. Math. Monthly 90 (1983).
