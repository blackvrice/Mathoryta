# 수치 정책 (오류 · 특수값 · 허용 오차 · 정밀도 · 결정론)

Mathoryta 의 모든 알고리즘이 따르는 공통 규칙. 알고리즘별 세부 사항은 [docs/algorithms/](../algorithms/) 와 각 헤더 상단 주석.

## 1. 오류 정책

세 종류의 실패를 구분한다 (`base/MathError.hpp`).

| 종류 | 예 | 표현 |
|---|---|---|
| 입력 · 수치 실패 | 빈 데이터, 표본 부족, 특이 행렬, 정의역 밖, 영벡터 정규화, 4 차 이상 근 (미지원) | `MathResult<T> = std::expected<T, MathError>` |
| 프로그래머 오류 | `DynamicMatrix` 연산자의 차원 불일치, 범위 밖 `at()` | `MATHORYTA_EXPECTS` → 메시지 후 `std::abort` (Release 에서도 켜짐, O(1) 비교) |
| IEEE 특수값 | NaN · ±Inf 입력 | 기본은 전파 — 아래 3 장 |

- 고정 크기 형식 (`FixedVector` · `FixedMatrix`) 의 차원 불일치는 컴파일 오류다.
- 동적 형식에서 검사 결과를 값으로 받으려면 연산자 대신 이름 있는 함수 (`add` · `multiply` · `solve` …) 를 쓴다.
- 예외를 던지지 않는다. 할당 실패 (`std::bad_alloc`) 만 표준 컨테이너에서 전파될 수 있다.
- `MathError` 는 할당이 없는 값 (코드 + 정적 문자열) 이다. SDK 경계에서 `toAxiontelaError` · `toAxiontelaResult` 로 `axiontela::Error` 로 옮긴다.

### MathErrorCode → Axiontela ErrorCode

| MathErrorCode | 뜻 | axiontela::ErrorCode |
|---|---|---|
| InvalidArgument | 인자 값이 유효하지 않음 (음수 창 크기, 구간 수 0 …) | InvalidArgument |
| DimensionMismatch | 길이 · 차원이 맞지 않음 | InvalidArgument |
| EmptyInput | 빈 입력 | InvalidArgument |
| InsufficientData | 표본이 부족 (표본 분산 n < 2 …) | InvalidArgument |
| DomainError | 정의역 밖 (분산 0 인 데이터의 z-점수, 퇴화 삼각형의 무게중심 좌표 …) | InvalidArgument |
| DivisionByZero | 영벡터 정규화 등 | InvalidArgument |
| SingularMatrix | 피벗 0 (또는 허용치 이하) | InvalidArgument |
| NotConverged | 반복 알고리즘 비수렴 (v0.1 에는 사용처 없음 — v0.2 반복 해법부터) | InvalidArgument |
| Overflow | 결과가 표현 범위를 넘음 | OutOfRange |
| NonFiniteInput | 전파가 정의되지 않는 연산에 NaN/Inf | InvalidArgument |
| AliasingViolation | 출력 뷰가 입력과 부분적으로 겹침 | InvalidArgument |
| Unsupported | 이 버전에서 지원하지 않는 경우 | Unsupported |
| OutOfRange | 인덱스 · 매개변수 범위 밖 | OutOfRange |

(정확한 대응은 `src/base/MathError.cpp` 의 `toAxiontelaError` — 메시지는 `describe()`, context 는 "mathoryta". Axiontela 0.1.0 의 ErrorCode 집합은 고정되어 있어 새 코드를 추가하지 않는다.)

## 2. 숫자 형식 지원 범위

| 개념 | 형식 | 지원 |
|---|---|---|
| `StandardReal` | float · double · long double | 모든 컴파일된 알고리즘 (명시적 인스턴스화). 다른 형식은 컴파일 오류 (링크 오류가 아니라) |
| `Real` | 위 + 구현 확장 부동소수점 | 헤더 전용 템플릿 (노름 · 기하 질의 등) |
| `Integer` | bool 제외 정수 | 원소 단위 산술 · 내적 · 전치 · 행렬 곱. 넘침은 호출자 책임 |

정수와 실수에서 같은 의미를 보장할 수 없는 연산 (나눗셈 · 노름 · 정규화 · 역행렬 · 통계 · 다항식) 은 `Real` / `StandardReal` 로 제한한다.
MSVC 에서 `long double` 은 `double` 과 같은 64 비트 형식이다 — long double 의 추가 정밀도는 GCC/Clang x86-64 (80 비트) 에서만 있다.

## 3. NaN · Inf · 결측값

- 산술 결과 (합 · 평균 · 분산 · 내적 · 행렬 곱 · 행렬식) 는 IEEE 754 규칙대로 전파한다. 오류가 아니다.
- 순서가 필요한 연산 (median · quantile · mode · min · max · range · normalizeMinMax · 순위 · spearman) 은 NaN 이 있으면 `NonFiniteInput`. ±Inf 는 순서가 있으므로 허용.
- `inverse` · `solve` 는 입력에 NaN · Inf 가 있으면 `NonFiniteInput` (피벗 선택이 무의미해진다). 2 · 3 차 방정식 해법도 마찬가지.
- 결측값 표현은 NaN 이다. 제외하려면 `removeNonFinite` 로 먼저 거른다 (할당). 자동으로 건너뛰지 않는다 — 조용히 표본 수가 바뀌는 것을 막기 위해.
- `RunningStatistics` 의 최소 · 최대는 NaN 을 무시하지만 평균 · 적률은 전파한다. `Histogram` 은 NaN 을 `nonFinite` 에 센다.

## 4. 허용 오차와 근사 비교

`Tolerance<T>{absolute, relative}`: `|a − b| <= max(absolute, relative · max(|a|, |b|))`.

| 생성 | 값 |
|---|---|
| `Tolerance<T>::exact()` | 0, 0 |
| `Tolerance<T>::defaults()` | 1024 ε, 1024 ε |
| `Tolerance<T>::epsilons(k)` | k ε, k ε |

- NaN 은 무엇과도 같지 않다. 같은 부호의 Inf 끼리는 같다.
- `ulpDistance(a, b)` (float · double): 두 값 사이의 표현 가능한 수의 개수. 정확도 시험 · 결정론 확인에 쓴다. NaN 이 있으면 최댓값.
- 라이브러리 내부의 "0 판정" 은 문서화된 곳에서만 한다: 소거의 특이 판정 (정확한 0 또는 사용자 `pivotTolerance`), 계수 (`max(m,n)·ε·max|a|` 기본), 기하의 평행 판정 (`ε · |d₁||d₂|`), `orientation` 의 Collinear.

## 5. 정밀도 정책 (`PrecisionPolicy`)

| 정책 | 방법 | 합의 오차 한계 | 비용 (측정: BENCHMARK_RESULTS) |
|---|---|---|---|
| Fast | 순서대로 누적 | (n−1) ε Σ\|xᵢ\| | 기준 |
| Balanced (기본) | 128 개 블록 순서 합 + 블록 사이 쌍별 재귀 | ≈ (128 + log₂ n) ε Σ\|xᵢ\| | Fast 와 비슷 |
| Accurate | Neumaier 보상 합 | 2ε\|S\| + O(n ε²) Σ\|xᵢ\| | Fast 의 약 1.3~1.5 배 (평균), 측정값 참조 |

- 적용 대상: `sum` · `dot` · `mean` · `variance` · 공분산 · 회귀 등 누적. 행렬 곱 · 소거 · 기하는 정책을 받지 않으며 연산 순서를 문서에 고정한다.
- "Deterministic" 은 정밀도 정책이 아니라 빌드 설정이다 (6 장). v0.1 의 모든 정책은 순차 · 고정 순서라 그 자체로 같은 바이너리에서 재현 가능하다.
- float 로 수백만 개를 Accurate 로 더해도 둘째 항 (n ε² Σ\|부분합\|) 때문에 상대 오차가 1e-5 수준까지 커질 수 있다 — 긴 float 합은 double 로 누적한다 (`tests/unit/test_base.cpp` 에서 확인).

### 분산 · 누적 통계의 정확도

| 알고리즘 | 상대 오차 한계 (κ = √(1 + x̄²/s²)) | 측정 (n = 10⁴, x̄ = 10⁶, κ ≈ 3.5·10⁶) |
|---|---|---|
| `variance` (보정 2-패스) | c·(nε + n²ε²κ²) | 1.5·10⁻¹⁵ |
| `RunningStatistics` (Welford 갱신 · merge) | n·κ·ε | 8.0·10⁻¹¹ |

교과서 1-패스 공식 (Σx² − n x̄²) 은 κ² ε 수준의 오차로 음수 분산까지 낼 수 있어 쓰지 않는다. 출처: Chan, Golub, LeVeque (1983).

## 6. 결정론과 플랫폼 차이

| 보장 | 조건 |
|---|---|
| 같은 바이너리 · 같은 입력 → 비트 단위로 같은 결과 | 항상 (v0.1 은 전부 순차 실행, 연산 순서 고정) |
| 연속 버퍼와 보폭 뷰 → 같은 결과 | 항상 (같은 k 순서; `tests/regression`) |
| 블록 / 비블록 행렬 곱 경로 → 같은 결과 | 항상 (블록은 k 순서를 바꾸지 않는다) |
| 다른 컴파일러 · CPU 사이 비트 동일 | `MATHORYTA_ENABLE_DETERMINISTIC=ON` 빌드 + 소비자 코드도 FMA 축약 없음 + 초월 함수를 쓰지 않는 경로만 |
| Debug / Release 비트 동일 | MSVC x64 에서 확인 (회귀 해시 일치). 다른 컴파일러는 미검증 |

- FMA 축약: GCC 는 GNU 모드에서 `-ffp-contract=fast` 가 기본이고, Clang 은 `on` (식 안 축약) 이 기본이다 — ARM64 · FMA 지원 x86 빌드에서 결과가 달라질 수 있다. `MATHORYTA_ENABLE_DETERMINISTIC` 은 Mathoryta 가 컴파일한 코드에 `-ffp-contract=off -fno-fast-math` (GCC/Clang) 또는 `/fp:precise` (MSVC, VS2022 는 `/fp:contract` 없이 축약하지 않는다) 를 건다. **헤더 템플릿은 소비자의 플래그로 컴파일된다** — 소비자도 같은 플래그가 필요하다.
- 초월 함수 (`sin` · `exp` · `cbrt` · `acos` · `atan2` · `hypot`) 는 플랫폼 libm 마다 마지막 비트가 다를 수 있다. 이를 쓰는 결과 (3 차 방정식의 Cardano · 삼각 해법, 좌표 변환, 각도, 기하 평면 정규화) 는 플랫폼 간 비트 동일을 보장하지 않는다. `+ − × ÷ √` 은 IEEE 754 가 정확한 반올림을 보장한다.
- x87 (32 비트 x86) 확장 정밀도는 지원 대상이 아니다.
- `fast-math` 류 옵션 (`-ffast-math`, `/fp:fast`) 으로 소비자가 헤더를 컴파일하면 NaN 검사 (`std::isnan`) 가 제거될 수 있다 — 지원하지 않는다.
- 회귀 해시 (`tests/regression`) 는 결정론 빌드에서만 비교한다. 현재 고정값은 MSVC 19.44 x64 에서 만든 것이며 Linux GCC (-ffp-contract=off, x86-64 SSE2) 에서도 같아야 하지만 **아직 실행해 보지 않았다** (미검증).

## 7. 오버플로 · 언더플로

- `stableNorm` · 행렬 Frobenius 노름: 크기 조정 제곱합 (LAPACK `dnrm2` 방식) — 결과가 표현 가능하면 넘치지 않는다. `norm()` (FixedVector) 은 빠른 경로이며 넘칠 수 있다 (문서화).
- 2 차 방정식: 계수를 2 의 거듭제곱으로 크기 조정 (정확) 해 1e±200 규모에서도 판별식이 넘치지 않는다.
- 행렬식: LU 피벗의 곱이라 큰 행렬에서 넘치거나 언더플로할 수 있다 (결과가 Inf / 0). 로그 행렬식은 v0.2.
- 좌표 변환의 반지름은 `hypot` (넘침 안전).

## 8. 정책 지원표 (v0.1.0)

| 기능 | PrecisionPolicy | NaN 정책 | 결정론 (같은 바이너리) | 스레드 안전 |
|---|---|---|---|---|
| sum · dot · mean · variance · covariance · regression | 3 가지 모두 | 전파 | 예 | 순수 함수 |
| median · quantile · mode · min/max · spearman | — | NonFiniteInput | 예 | 순수 함수 |
| 행렬 곱 · 노름 · 소거 | — (k 순서 고정) | 곱 · 행렬식 전파, inverse/solve 는 NonFiniteInput | 예 | 순수 함수 (출력 뷰는 호출자 소유) |
| 다항식 · 방정식 | — | 방정식 NonFiniteInput, evaluate 전파 | 예 | 값 타입 |
| 기하 | — | 전파 (결과 NaN / nullopt) | 예 | 순수 함수 |
| RunningStatistics | — | 평균 · 적률 전파 | 예 (merge 순서가 같으면) | 객체당 한 스레드, merge 로 합침 |
