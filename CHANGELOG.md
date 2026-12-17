# Changelog

형식: [Keep a Changelog](https://keepachangelog.com/), 버전: [SemVer](https://semver.org/) (0.x 는 MINOR 마다 ABI 가 바뀔 수 있다).
회귀 해시 (`tests/regression`) 가 바뀌는 변경은 반드시 여기에 적는다.

## [0.1.0] — 미출시 (2026-12-16 개발 완료, 릴리스 공개 전)

### 추가

- **프로젝트 · 빌드**: C++23 · CMake 3.28 모듈 시스템 (`cmake/MathorytaModuleGraph.cmake`), 타깃 `Mathoryta::Base` · `Algebra` · `LinearAlgebra` · `Geometry` · `Statistics` · `Math`.
  옵션 `MATHORYTA_BUILD_TESTS/EXAMPLES/BENCHMARKS` · `ENABLE_SANITIZERS` · `ENABLE_TSAN` · `ENABLE_DETERMINISTIC` · `WARNINGS_AS_ERRORS` · `INSTALL` · `BUILD_SHARED_LIBS`. 프리셋 Windows MSVC (+ASan · 결정론 · 공유 · SOURCE) · Linux GCC (+ASan) · Linux Clang (+TSan) · macOS.
- **Axiontela 0.1.0 연동**: `mathoryta.lock.json` (플랫폼별 SHA-256), PACKAGE · SYSTEM · SOURCE 모드, 연결된 버전이 잠금 파일과 정확히 같아야 구성 진행.
- **Base**: `MathError` / `MathResult` (할당 없음, `toAxiontelaError/Result`), `MATHORYTA_EXPECTS`, 개념 `Real` · `StandardReal` · `Integer` · `Arithmetic`, `NumericTraits` · `Tolerance` · `approxEqual` · `ulpDistance` · `isFinite`, `PrecisionPolicy` (Fast · Balanced · Accurate), `NeumaierSum` · `sum` · `sumIndexed` · `dotIndexed`, `version()` · `isAbiCompatible`.
- **Algebra**: `Polynomial<T>` (Horner · 미분 · 적분 · 정적분 · 산술 · 장제법 · `fromRoots` · 3 차 이하 실근), `solveLinear` · `solveQuadratic` · `solveQuadraticComplex` · `solveCubic` (fma 판별식 · 크기 조정 · 상쇄 없는 공식 · Newton 보정).
- **LinearAlgebra**: `FixedVector` · `FixedMatrix` (constexpr) · `DynamicVector` · `DynamicMatrix` (할당자 · `pmr`) · `VectorView` · `MatrixView` (보폭 · 행/열 우선 · 블록 · 전치 · `toMdspan`), 별칭 검사 뷰 커널 (`addInto` … `multiplyInto` · `transposeInPlace`), 블록 gemm (k 순서 고정 — 결정론), 노름 (넘침 안전 Frobenius), 행 · 열 연산, Gram–Schmidt, 부분 피벗 가우스 소거 (`determinant` · `inverse` · `solve` · `conditionNumber`), 완전 피벗 `rank`, Axiontela `Vec2/3/4` · `Quat` · `Mat4` 변환.
- **Geometry**: 점 · 직선 · 반직선 · 선분 · 평면 · 삼각형 · 원/구 · AABB/사각형 · 타원, 최근접점 · 거리 · 교차 · 겹침, 넓이 · 둘레 · 부피 · 무게중심 좌표, 다각형 (넓이 · 둘레 · 중심 · 포함 · 볼록), `orient2d/3d` · `inCircle` · `orientation`, 극 · 구 · 원통 좌표.
- **Statistics**: 평균 (가중 · 기하 · 조화) · 중앙값 · 최빈값 · 분위수 · 백분위수 · 분산 (보정 2-패스) · 표준편차 · 표준오차 · 범위 · 왜도 · 첨도 · z-점수 · 최소최대 정규화 · 이동 평균 · `removeNonFinite`, `RunningStatistics` (Welford · merge), `histogram`, `covariance` · `pearson` · `spearman` · `ranks` · `covarianceMatrix` · `correlationMatrix`, `linearRegression`.
- **시험**: 모듈별 단위 시험 (그 모듈만 링크), 정확도 (이론 한계), 회귀 (정확값 · 비트 일관성 · 결정론 해시), 스트레스, 모듈 의존 검사, 공개 헤더 단독 컴파일, 예제 실행.
- **벤치마크**: `mathoryta_bench` (gemm · gemv · dot · LU · 통계 · 다항식 · 기하) — 결과 `docs/performance/BENCHMARK_RESULTS.md`.
- **패키지**: `tools/package.cmake` (`Mathoryta-<ver>-<os>-<arch>-<compiler>`, Debug + Release, manifest · 체크섬 · PDB 아카이브), `tools/test_consumer.cmake` (체크섬 · 소비자 빌드 · 다른 Axiontela 버전 거부 음성 시험), `packaging/consumer` 템플릿.
- **CI**: `.github/workflows/ci.yml` (Windows MSVC · ASan · 결정론, Linux GCC · ASan/UBSan · 결정론, Linux Clang · TSan, macOS, 정적 분석, 패키지 · 소비자) — 아직 실행되지 않음.
- **문서**: AGENTS · README · API · ARCHITECTURE · NUMERICS · 알고리즘 5 종 · CODING_STANDARDS · DEPENDENCIES · QUICKSTART · SOURCE_MAP · ROADMAP · Axiontela 분석 · 벤치마크 결과.

### 플랫폼 검증

- Windows x64 MSVC 19.44 (로컬), Linux x64 GCC 14.2 (Ubuntu 24.04 Docker) — 빌드 · 시험 · 패키지 · 소비자. Linux Clang · macOS 미검증.
- GCC 14 `-O3` 의 거짓 `-Warray-bounds` 를 피하려고 `Polynomial::coefficient` 를 컴파일된 정의로 옮김 (동작 동일).

### 회귀 해시 (결정론 빌드, MSVC 19.44 x64 에서 생성 · GCC 14.2 에서 동일 확인)

| 항목 | 해시 |
|---|---|
| gemm 33×200×17 | `0xd7b5b82b33d23232` |
| lu inverse/det/solve | `0x141836a81651f44e` |
| statistics | `0x9e508b72a0a99391` |
| algebra | `0xdebcec69c0684cbc` |
