# 행렬 곱 (gemm) · 행렬-벡터 곱 · 노름

구현: `include/mathoryta/linalg/Operations.hpp` (`detail::gemm` · `multiplyInto` · `norm`), 인스턴스: `src/linalg/DynamicMatrix.cpp`.

| 항목 | 내용 |
|---|---|
| 목적 | C = α·A·B + β·C (A: M×K, B: K×N), y = A·x, 행렬 노름 (1 · ∞ · Frobenius · MaxAbs) |
| 수학적 정의 | C(i,j) = α Σ_{k=0}^{K−1} A(i,k) B(k,j) + β C(i,j) |
| 시간 복잡도 | O(M·N·K) (gemm), O(M·N) (gemv · 노름) |
| 공간 복잡도 | 추가 O(1). α ≠ 1 또는 β ≠ 0 이면 O(M·N) 임시 (곱을 먼저 모은 뒤 한 번에 결합) |
| 스레드 안전 | 순수 함수. 출력 뷰는 호출자 소유 — 같은 출력에 동시에 쓰지 않는다 |

## 구현 방식

1. **경로 선택**: A · B · C 가 모두 연속 행 우선이면 블록 커널, 아니면 보폭 일반 경로. 결과는 두 경로가 비트 단위로 같다.
2. **블록 커널** (i-k-j 순서): K 를 `kBlockK = 128`, N 을 `kBlockN = 256` 블록으로 나눈다. 안쪽 루프는 C 의 행 조각에
   `A(i,k) · B(k, j0..j1)` 을 더하는 연속 접근 (자동 벡터화 대상) 이다. k 블록은 0 부터 차례로 처리하므로 각 C(i,j) 에 대한
   누적 순서는 항상 k = 0, 1, …, K−1 — 블록 크기는 결과에 영향을 주지 않는다.
3. **β = 0** 이면 C 를 읽지 않는다 (C 의 쓰레기값 · NaN 이 결과에 섞이지 않는다 — BLAS 규약).
4. **별칭**: 출력 C 가 A 또는 B 와 메모리가 겹치면 `AliasingViolation` (몰래 임시를 만들지 않는다). 겹침 판정은 주소 범위 기준 (`mayAlias`).
5. **Frobenius · 2-노름**: 크기 조정 제곱합 (`ScaledSumSquares`, LAPACK `dlassq` 방식) — 결과가 표현 가능하면 넘치지 않는다.

## 수치 안정성 · 허용 오차

- 표준 원소별 한계: |C − fl(AB)| ≤ γ_K |A||B|, γ_K = Kε/(1 − Kε) (Higham 2002, 3.5 절). FMA 축약이 있으면 한계는 같거나 더 좋지만 비트 패턴이 달라진다.
- 정확도 시험은 이 한계를 그대로 쓴다 (넓히지 않음): `tests/accuracy/test_accuracy.cpp` "gemm: componentwise error bound".

## 제한 사항

- 레지스터 블로킹 · 명시적 SIMD · 멀티스레드 없음 (v0.7 · v0.8). 측정 처리량은 약 10 GFLOP/s (double, i7-14700K, 단일 스레드) — 최적화된 BLAS 보다 훨씬 느릴 것으로 예상하지만 **비교 측정은 하지 않았다**.
- Strassen 류 알고리즘은 쓰지 않는다 (오차 한계가 원소별이 아니게 된다).

## 검증

| 성질 | 시험 |
|---|---|
| 원소별 오차 한계 (블록 경계 130 · 260 · 300 포함) | accuracy "gemm: componentwise error bound" |
| I·A = A 정확, (Aᵀ)ᵀ = A, (AB)ᵀ = BᵀAᵀ 비트 동일 | accuracy "Matrix identities" |
| 연속 / 열 우선 보폭 경로 비트 동일, 반복 실행 동일 | regression "Bitwise consistency" |
| 결정론 빌드의 결과 해시 고정 | regression "Frozen bit patterns" |
| 0 크기 (3×0 · 0×4) | stress "Empty and zero-sized inputs" |
| Frobenius 넘침 · 언더플로 안전 | stress "Norms do not overflow" |

## 참고

- N. J. Higham, *Accuracy and Stability of Numerical Algorithms*, 2nd ed., SIAM 2002, 3 장.
- K. Goto, R. van de Geijn, "Anatomy of High-Performance Matrix Multiplication", ACM TOMS 34(3), 2008 (향후 최적화 참고).
- LAPACK `dlassq` (크기 조정 제곱합).
