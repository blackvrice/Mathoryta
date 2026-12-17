# Mathoryta 로드맵

버전 번호는 고정 목표가 아니다. 우선순위 · 구현 난이도 · 다른 SDK 의 요구에 따라 버전을 추가하거나 범위를 옮긴다.
각 버전은 이전 버전의 시험 · 정확도 기준을 깨지 않고 확장한다. 아래 "선행 조건" 은 그 버전이 의존하는 이전 결과.

## v0.1.0 — Mathematics Foundation (현재)

| 항목 | 상태 |
|---|---|
| 독립 프로젝트 · CMake 모듈 시스템 · 프리셋 | 완료 |
| Axiontela 0.1.0 바이너리 연동 (PACKAGE · SYSTEM · SOURCE, 잠금 파일) | 완료 (Windows 에서 PACKAGE 모드 확인) |
| Base: MathError/MathResult · 개념 · NumericTraits · Tolerance · PrecisionPolicy · 합 · 버전 | 완료 |
| Algebra: Polynomial · 1~3 차 방정식 | 완료 |
| LinearAlgebra: Fixed/Dynamic Vector/Matrix · 뷰 · 연산 · 가우스 소거 (det · inverse · solve · rank · cond) · Axiontela 변환 | 완료 |
| Geometry: 기본 도형 · 질의 · 넓이/부피 · 다각형 · 술어 · 좌표계 | 완료 |
| Statistics: 기술 · 누적 · 히스토그램 · 상관 · 단순 회귀 | 완료 |
| 오류 · 정확성 정책 (NUMERICS.md) | 완료 |
| 단위 · 정확도 · 회귀 · 스트레스 · 의존 그래프 · 헤더 단독 컴파일 · 예제 시험 | 완료 (Windows MSVC) |
| 기초 벤치마크 · 결과 기록 | 완료 (Windows MSVC, i7-14700K) |
| 정적 바이너리 패키지 · 외부 소비자 검증 | 완료 (windows-x64-msvc) |
| CI/CD (GitHub Actions) | 작업 정의 완료 · **실행 미검증** (원격 Push 하지 않음) |
| Linux GCC 빌드 · 시험 · 패키지 · 소비자 | **검증** (GCC 14.2, Ubuntu 24.04 컨테이너, 로컬 Docker) |
| Linux Clang · macOS 빌드 · 시험 | **미검증** |

### 의존성 갱신 대기

- Axiontela 0.3.0 (Threading & Task System) 은 소스가 `main` 에 있지만 태그 · 릴리스 · 패키지가 없다 (2026-12-16). 배포되면 잠금 파일 갱신 + Mathoryta MINOR 올림 + API 재분석 — v0.8 Parallel 의 기반 후보.

## v0.2.0 — Advanced Linear Algebra

- 공개 분해 형식: LU (내부 `detail::lu*` 를 공개 API 로), QR (Householder), Cholesky, LDLᵀ
- SVD (Golub–Kahan), 대칭 고윳값 (Jacobi / QR 반복), 일반 고윳값 · 고유벡터 (Hessenberg + shifted QR), Schur
- 선형 해법: 최소제곱 (QR), 반복 해법 (Conjugate Gradient · Jacobi · Gauss–Seidel · GMRES) — `NotConverged` · 수렴 정보 반환
- 희소 행렬: COO · CSR · CSC, SpMV, 희소 산술, 희소 반복 해법
- `DiagonalMatrix` · `SymmetricMatrix` (저장 절약), 로그 행렬식, 크기에 따른 알고리즘 선택
- 다항식 4 차 이상 근 (동반 행렬 고윳값)
- 행렬 연산 최적화 (레지스터 블로킹 — SIMD 없이)
- 선행 조건: v0.1 의 LU · gemm · 뷰. 검증: 분해 복원 오차, 직교성 오차 ‖QᵀQ − I‖, 잔차

## v0.3.0 — Numerical Analysis

- 근 찾기 (Bisection · Newton · Secant · Brent · 고정점), 보간 (선형 · 다항 · Lagrange · Newton · Cubic Spline · Hermite · B-spline · Bezier)
- 수치 미분 (전진 · 후진 · 중앙 · 고차 · Gradient · Jacobian · Hessian), 수치 적분 (사각형 · 사다리꼴 · Simpson · Gauss · Adaptive · Romberg · Monte Carlo)
- ODE (Euler · 개선 Euler · RK4 · 적응 RK (Dormand–Prince) · IVP · BVP (shooting))
- 모든 반복 알고리즘: 허용 오차 · 최대 반복 · 수렴 여부 · 실패 원인 반환 (공통 결과 형식)
- 새 모듈 `Numerical` (의존: Base, LinearAlgebra). 선행 조건: v0.2 해법 (Newton 계 · BVP)

## v0.4.0 — Statistics & Probability

- 새 모듈 `Probability`: Uniform · Normal · Bernoulli · Binomial · Poisson · Exponential · Gamma · Beta · Log-normal · Student t · χ² · 다변량 정규 (PDF/PMF · CDF · 분위수 · 기댓값 · 샘플링). 난수 엔진은 외부에서 받는다 (기본: Axiontela `CounterRng`) — 같은 시드 재현 범위 명시
- 통계 확장: 다항 · 다변량 회귀 (QR), 신뢰구간, 가설 검정 (t · χ² · …), PCA (SVD), Monte Carlo
- 선행 조건: v0.2 (QR · SVD), v0.6 의 특수 함수 일부 (incomplete gamma/beta) — 필요하면 Special 을 앞당긴다

## v0.5.0 — Optimization

- Gradient Descent · SGD · Momentum · Newton · Gauss–Newton · Levenberg–Marquardt · CG · BFGS · L-BFGS · Nelder–Mead · Line Search · Trust Region
- Linear Programming (simplex / interior point), Quadratic Programming, 제약 최적화, 비선형 최소제곱, Simulated Annealing, 다목적 기반
- 사용자 정의: 목적 · Gradient · Hessian · 제약 · 초기값 · 학습률 · 허용 오차 · 최대 반복 · 종료 조건 · Callback. 결과: 최종 파라미터 · 목적값 · 반복 수 · 수렴 여부 · 종료 원인

## v0.6.0 — Transform & Special Functions

- 새 모듈 `Transform`: DFT · FFT (scalar 먼저, 정확성 검증 후 최적화) · IFFT · Real FFT · DCT · DST · Convolution · Cross-correlation
- 새 모듈 `Special`: Gamma · Beta · erf · erfc · Bessel · logistic · logit · sinc · Legendre · Chebyshev · Hermite · Laguerre (표준 라이브러리 함수 우선 — `std::tgamma` · `std::erf` · `<cmath>` special math 가용성은 플랫폼별 확인: libc++ 는 C++17 special math 를 제공하지 않는다)
- 새 모듈 `Combinatorics`: 계승 · 순열 · 조합 · 이항계수 · 소수 · 소인수분해 · 모듈러 산술 · 모듈러 거듭제곱 · Fibonacci (넘침 방지 · 반환 형식 범위 명시). 암호용 수론은 Security SDK

## v0.7.0 — SIMD Optimization

- 새 모듈 `SIMD`: SSE2 · SSE4.1 · AVX · AVX2 · AVX-512 · NEON, runtime dispatch, scalar fallback, 지원하지 않는 명령어는 실행하지 않음
- **선행 결정**: CPU 기능 감지 — Axiontela 0.1.0 `CpuInfo` 에 SIMD 플래그가 없다 (analysis/AXIONTELA_ANALYSIS.md). Axiontela 에 추가 (선호) 또는 Mathoryta 내부 감지
- 대상: 벡터 산술 · 내적 · 행렬 곱 · 전치 · 통계 reduction · 다항식 평가 · FFT · 일괄 기하
- scalar 결과와의 정확도 비교 + 측정된 성능 향상이 있을 때만 기본 활성화. 결정론 모드에서는 reduction 순서를 고정

## v0.8.0 — Parallel Mathematics

- 새 모듈 `Parallel`: Axiontela `JobSystem` · `parallelFor` 기반 (자체 스레드 풀 없음)
- 병렬 행렬 곱 · 벡터 연산 · reduction · 통계 · FFT · 샘플링 · 수치 해법, 일괄 계산, 작업 분할, 취소
- `ExecutionPolicy`: Sequential · Parallel · Vectorized · ParallelVectorized · Deterministic · Auto (작은 문제는 순차 자동 선택). 정책별 정확성 · 재현성 · 스레드 안전 보장 문서화. TSan CI

## v0.9.0 — Interoperability & Packaging

- C ABI (opaque handle · 행렬/벡터 버퍼 인터페이스), Nova FFI, C# · Rust · Python 예제, 동적 바이너리 패키지

## v0.10.0 — Advanced Geometry

- Convex hull · 삼각분할 · OBB · 원기둥 · 원뿔 · 견고한 술어 (Shewchuk 적응 정밀), 정밀도 · 안정성 개선

## v0.11.0 — Performance & Platform Expansion

- 전체 알고리즘 성능 분석 (외부 라이브러리 비교 벤치마크 — 라이선스 확인 후 선택 의존), 메모리 · 병렬 최적화, ARM64 확대, 빌드 시간

## v0.12.0 이후 — Stabilization → v1.0.0

- API · ABI 안정화, 정확성 검증 확대, Fuzz · Stress, 외부 SDK 통합, Migration Guide, 문서 완성
- v1.0.0: 필수 기능 · 정확성 검증 · 주요 플랫폼 실행 검증 · API/ABI 정책 · 패키지 배포 · 장기 유지보수 체계

## 플랫폼 상태

"검증" 은 이 저장소에서 실제로 실행한 결과가 있다는 뜻이다. 실행하지 않은 것은 모두 미검증.

| 플랫폼 | 구현 | 빌드 | 시험 실행 | 패키징 | 소비자 검증 | 비고 |
|---|---|---|---|---|---|---|
| Windows x64 / MSVC 19.44 | 예 | **검증** (Debug · Release · 결정론 · ASan · 공유) | **검증** | **검증** | **검증** | 로컬 (2026-12-16) |
| Linux x64 / GCC 14.2 | 예 | **검증** (Debug · Release · 결정론 · ASan+UBSan) | **검증** | **검증** | **검증** | Ubuntu 24.04 Docker 컨테이너 (2026-12-17). 회귀 해시 MSVC 와 비트 동일. GitHub Actions 에서는 미실행 |
| Linux x64 / Clang | 예 | 미검증 | 미검증 | 미검증 | 미검증 | Axiontela SOURCE 모드 (공개 패키지 없음) |
| macOS ARM64 / Apple Clang | 예 | 미검증 | 미검증 | 미검증 | 미검증 | 기본 FMA 축약 (`-ffp-contract=on`) — 회귀 해시는 결정론 빌드에서만 |
| Windows ARM64 · Linux ARM64 · macOS x64 · Android · iOS · WebAssembly · RISC-V 64 | — | — | — | — | — | 향후 (v0.11) |

(Windows 행의 각 구성별 결과는 DEVELOPMENT_LOG 2026-12-16 항목에 기록. 공유 · ASan 구성 결과는 그 항목에 적힌 대로만 유효하다.)
