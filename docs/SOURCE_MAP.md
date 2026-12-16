# Source map

모듈 하나 = `include/mathoryta/<dir>/` (공개) + `src/<dir>/` (구현) + `tests/unit/test_<dir>*.cpp`. 의존은 `cmake/MathorytaModuleGraph.cmake`.

| 모듈 | 공개 API | 구현 (컴파일됨) | 단위 시험 | 의존 |
|---|---|---|---|---|
| Base | `base/Base.hpp` (개념 · 별칭) `MathError.hpp` `NumericTraits.hpp` `Policy.hpp` `Summation.hpp` `MathVersion.hpp`, 생성 `base/Version.hpp` (`cmake/Version.hpp.in`) | `src/base/MathError.cpp` (이름 · describe · Axiontela 변환 · 계약 위반 중단) `Version.cpp` | `test_base.cpp` | Axiontela::Base |
| Algebra | `algebra/Algebra.hpp` (우산) `Equation.hpp` `Polynomial.hpp` | `src/algebra/Equation.cpp` (1~3 차) `Polynomial.cpp` | `test_algebra.cpp` | Base |
| LinearAlgebra | `linalg/LinearAlgebra.hpp` (우산) `FixedVector.hpp` `FixedMatrix.hpp` `DynamicVector.hpp` `DynamicMatrix.hpp` `VectorView.hpp` `MatrixView.hpp` `Operations.hpp` (커널 · gemm) `Elimination.hpp` (LU · det · inverse · solve · rank · cond) `AxiontelaInterop.hpp` | `src/linalg/DynamicMatrix.cpp` (gemm 인스턴스) `Elimination.cpp` (LU 커널 인스턴스) | `test_linalg_fixed.cpp` `_dynamic` `_views` `_elimination` `_interop` | Base, Axiontela::Math |
| Geometry | `geometry/Geometry.hpp` (우산) `Primitives.hpp` `Queries.hpp` `Measure.hpp` `Coordinates.hpp` | `src/geometry/Geometry.cpp` (다각형) | `test_geometry.cpp` | Base, LinearAlgebra |
| Statistics | `statistics/Statistics.hpp` (우산) `Descriptive.hpp` `RunningStatistics.hpp` `Histogram.hpp` `Correlation.hpp` `Regression.hpp` | `src/statistics/Descriptive.cpp` `Correlation.cpp` `Regression.cpp` `StatisticsDetail.hpp` (모듈 내부) | `test_statistics.cpp` | Base, LinearAlgebra |
| (전체) | `mathoryta/Mathoryta.hpp` | — | — | 위 전부 (`Mathoryta::Math`) |

## 시험

| 경로 | 내용 | 링크 | ctest 레이블 |
|---|---|---|---|
| `tests/unit/` | 모듈별 단위 시험 | 그 모듈만 | `unit` |
| `tests/accuracy/test_accuracy.cpp` | 이론 오차 한계 시험 (gemm · solve · inverse · det · Hilbert · 근 · 통계 · 회귀 · 합 · 다각형) | Math + Axiontela::Random | `accuracy` |
| `tests/regression/test_regression.cpp` | 정확값 고정 · 비트 일관성 · 결정론 빌드 해시 | 같음 | `regression` |
| `tests/stress/test_stress.cpp` | 극단 크기 · 빈/퇴화 입력 · NaN · 대용량 | 같음 | `stress` |
| `tests/support/TestRandom.hpp` | CounterRng 기반 결정론 double 생성 | | |
| `tools/check_module_deps.cmake` | 모듈 그래프 · include · 금지 헤더 검사 | | `deps` |
| `tests/CMakeLists.txt` 의 `mathoryta_header_check` | 공개 헤더 단독 컴파일 (빌드 대상) | | |
| `examples/` | 예제 4 개 (모듈 단위 링크), ctest 로 실행 | 각 모듈 | `examples` |
| `tests/consumer/` | 패키지 소비자 (전체 + 모듈 단위 3 개) · `mismatch/` 음성 시험 | 설치된 패키지 | (tools/test_consumer.cmake) |
| `tests/third_party/doctest/` | doctest 2.5.0 — 읽지 않는다 | | |

## 빌드 · 패키징

| 파일 | 역할 |
|---|---|
| `CMakeLists.txt` | 옵션 · Axiontela 연결과 버전 검사 · 버전 헤더 생성 · 모듈 타깃 루프 · 하위 디렉터리 |
| `CMakePresets.json` | windows-msvc (+asan · deterministic · shared · source), linux-gcc (+asan), linux-clang (+tsan), macos-appleclang |
| `cmake/MathorytaModuleGraph.cmake` | 모듈 · 디렉터리 · 의존 (단일 출처) |
| `cmake/MathorytaCompilerSettings.cmake` | C++23 · 경고 · 런타임 · 결정론 플래그 (`mathoryta_fp`) · 새니타이저 |
| `cmake/MathorytaInstall.cmake` | 설치 · export · Config 파일 · 패키지 정보 (`build/<preset>/CMakeFiles/mathoryta-package-info.txt`) |
| `cmake/MathorytaConfig.cmake.in` | 소비자용 Config: Axiontela 해석 순서 · 버전 충돌 검사 · 컴포넌트 |
| `cmake/AxiontelaDependency.cmake` | PACKAGE · SYSTEM · SOURCE (Sonoryta 에서 복사, 버전 전달 수정) |
| `cmake/Version.hpp.in` | 버전 · ABI 네임스페이스 · detect_mismatch |
| `mathoryta.lock.json` | Axiontela 0.1.0 플랫폼별 URL · SHA-256 |
| `tools/package.cmake` | 바이너리 패키지 · manifest · 체크섬 · 심볼 아카이브 |
| `tools/test_consumer.cmake` | 패키지 소비자 검증 |
| `packaging/consumer/` | 하류 프로젝트 템플릿 (검증 스크립트가 빌드) |
| `benchmarks/bench_main.cpp` | 기초 벤치마크 |
| `build.cmd` | Windows: vcvars64 후 cmake/ctest 실행 |
| `.github/workflows/ci.yml` | CI 정의 (미실행) |
