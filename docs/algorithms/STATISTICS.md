# 통계 — 기술 통계 · 누적 통계 · 상관 · 회귀 · 히스토그램

구현: `include/mathoryta/statistics/` (헤더는 span 으로 넘기는 얇은 포장), 계산: `src/statistics/` (`Descriptive.cpp` · `Correlation.cpp` · `Regression.cpp` · `StatisticsDetail.hpp`).

| 항목 | 내용 |
|---|---|
| 목적 | 데이터 분석의 수학적 기반: 중심 경향 · 산포 · 형태 · 순서 통계 · 상관 · 단순 회귀 |
| 입력 | float · double · long double 의 연속 범위 (`std::vector` · `std::array` · `std::span` · `DynamicVector`) |
| 시간 복잡도 | 평균 · 분산 · 상관 O(n), 중앙값 O(n) 평균 (복사 + `nth_element`), 분위수 O(n log n) (복사 + 정렬), 순위 · 스피어만 · 최빈값 O(n log n), 공분산 행렬 O(n·p²) |
| 공간 복잡도 | 산술 통계 O(1), 순서 통계 O(n) 사본, `RunningStatistics` O(1) |
| 스레드 안전 | 순수 함수. `RunningStatistics` 는 객체당 한 스레드, `merge` 로 합친다 |

## 정의 · 구현 방식

| 기능 | 정의 / 방법 |
|---|---|
| 평균 | Σx / n, 합은 `PrecisionPolicy` (기본 Balanced) |
| 가중 평균 | Σwx / Σw (w ≥ 0, Σw > 0 — 아니면 DomainError) |
| 기하 · 조화 평균 | exp(mean(log x)), n / Σ(1/x). x ≥ 0 이어야 한다 (음수 → DomainError), 0 이 하나라도 있으면 0. 기하 평균은 로그 합으로 곱의 넘침을 피한다 |
| 분산 | **보정 2-패스**: S = Σ(x−x̄)² − (Σ(x−x̄))²/n, 표본 S/(n−1) · 모집단 S/n |
| 왜도 · 첨도 | 중심 모멘트 m₂ m₃ m₄ (2-패스). 모집단 g₁ = m₃/m₂^{3/2}, g₂ = m₄/m₂² − 3. 표본 보정 G₁ = g₁√(n(n−1))/(n−2), G₂ = ((n+1)g₂ + 6)(n−1)/((n−2)(n−3)) (SciPy bias=False 와 같은 정의) |
| 분위수 | Hyndman–Fan 7 형 (R · NumPy 기본): h = (n−1)p, 선형 보간 |
| 최빈값 | 정렬 후 가장 긴 같은 값 구간, 동률이면 가장 작은 값 |
| z-점수 · 정규화 | (x − x̄)/s, (x − min)/(max − min). 분산 · 범위 0 이면 DomainError |
| 이동 평균 | 창마다 보상 합을 갱신 (더하기 · 빼기) — 긴 계열에서도 누적 오차가 작다 |
| 공분산 · 피어슨 | 2-패스 (평균을 먼저 빼고 곱의 합). 피어슨은 [−1, 1] 로 자른다 |
| 스피어만 | 평균 순위 (동순위 = 순위 평균) 의 피어슨 |
| 공분산 행렬 | `MatrixView` (행 = 관측, 열 = 변수, 저장 순서 무관) → p×p 대칭 |
| 단순 회귀 | Sxy/Sxx (평균을 뺀 2-패스), R² = 1 − SSres/SStot, 잔차 표준오차 √(SSres/(n−2)) |
| 누적 통계 | Welford 의 평균 · M₂ 갱신을 M₃ · M₄ 까지 확장 (Terriberry, Pébay), `merge` 는 Chan 등의 병합식 |
| 히스토그램 | 같은 폭 구간, 마지막 구간만 위 경계 포함 (NumPy 와 같음), 범위 밖 · NaN 별도 카운트 |

## 수치 안정성 · 허용 오차

| 알고리즘 | 상대 오차 한계 (κ = √(1 + x̄²/s²)) | 측정 (tests/accuracy, n = 10⁴, x̄ = 10⁶, κ ≈ 3.5·10⁶) |
|---|---|---|
| 평균 (Balanced) | (128 + log₂n + 2)ε | 오차 0 (정확한 격자 데이터) |
| 분산 (보정 2-패스) | c·(nε + n²ε²κ²) | 1.5·10⁻¹⁵ |
| Welford 갱신 · merge | n·κ·ε | 8.0·10⁻¹¹ |

정확도 시험의 기준값은 정수 격자 (xᵢ = 10⁶ + kᵢ·2⁻¹⁶) 데이터의 정수 합으로 **정확히** 계산한다 — MSVC 에서 long double 이 double 이라 long double 기준이 믿을 수 없기 때문이다.

## 결측 · 특수값 정책

[NUMERICS.md 3 장](../architecture/NUMERICS.md#3-nan--inf--결측값) — 산술 통계는 NaN 전파, 순서 통계는 NonFiniteInput, 제외는 `removeNonFinite`.
빈 입력 EmptyInput, 표본 분산 n < 2 · 표본 왜도 n < 3 · 표본 첨도 n < 4 는 InsufficientData, 분산 0 인 데이터의 왜도 · 첨도 · z-점수는 DomainError.

## 제한 사항

- 다항 · 다변량 회귀, 신뢰구간, 가설 검정, PCA — v0.4 (QR · SVD 가 필요). 데이터프레임 · 파이프라인은 Data Processing SDK.
- 가중 분산 · 가중 분위수 없음.
- 순서 통계는 입력을 복사한다 (O(n) 할당) — 제자리 변형 API 는 필요가 확인되면 추가.

## 검증

| 성질 | 시험 |
|---|---|
| 정확값 (교과서 예제 · 손 계산), 왜도 · 첨도 (유리수 정확 계산 기준) | `tests/unit/test_statistics.cpp` |
| 큰 오프셋 데이터의 평균 · 분산 · Welford · merge vs 정확한 기준 | accuracy "Statistics: mean and variance of shifted data" |
| 잡음 없는 데이터의 회귀 계수 | accuracy "Linear regression recovers exact coefficients" |
| 2·10⁶ 표본 (U(0,1) 평균 · 분산 5σ), batch vs running | stress "Large inputs" |
| 빈 입력 · NaN · Inf 정책 | stress "Empty…", "Non-finite…" |
| 결정론 빌드 해시 | regression "Frozen bit patterns" |

## 참고

- T. F. Chan, G. H. Golub, R. J. LeVeque, "Algorithms for Computing the Sample Variance: Analysis and Recommendations", Amer. Statistician 37(3), 1983.
- B. P. Welford, "Note on a Method for Calculating Corrected Sums of Squares and Products", Technometrics 4, 1962.
- P. Pébay, "Formulas for Robust, One-Pass Parallel Computation of Covariances and Arbitrary-Order Statistical Moments", Sandia SAND2008-6212.
- R. J. Hyndman, Y. Fan, "Sample Quantiles in Statistical Packages", Amer. Statistician 50(4), 1996.
