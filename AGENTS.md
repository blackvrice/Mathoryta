# AGENTS.md — Mathoryta 작업 지침

AI 코딩 에이전트와 사람이 이 저장소에서 따르는 규칙. **전체 문서를 다 읽지 않는다** — 아래 표에서 작업에 필요한 것만.

## 1. 프로젝트

독립 C++23 범용 수학 SDK. 특정 엔진 · 애플리케이션 · OS 에 종속되지 않는다.
네임스페이스 `mathoryta` (파일 안에서는 `namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {` — ABI 태그), 패키지 `Mathoryta`,
타깃 `Mathoryta::<Module>` · `Mathoryta::Math` (전체), include `<mathoryta/<module>/File.hpp>`.
의존: Axiontela **0.1.0 정확히** (`mathoryta.lock.json`). Mathoryta 는 Compute · Scientific · ML · Dynamoryta 등 상위 SDK 를
include · 링크하지 않는다 (`tools/check_module_deps.cmake` 가 검사).

## 2. 작업 전에 읽을 것 (필요한 것만)

| 작업 | 읽을 문서 |
|---|---|
| 어떤 파일이 어디 있나 | [docs/SOURCE_MAP.md](docs/SOURCE_MAP.md) — 먼저 이것 |
| 모듈 API 사용 · 수정 | [docs/API.md](docs/API.md) 의 해당 모듈 절 + 해당 헤더 상단 주석 |
| 수치 정책 (오류 · NaN · 허용 오차 · 결정론 · FMA) | [docs/architecture/NUMERICS.md](docs/architecture/NUMERICS.md) |
| 알고리즘 수정 | [docs/algorithms/](docs/algorithms/) 의 해당 문서 (복잡도 · 안정성 · 검증 방법) |
| 새 모듈 · 모듈 간 의존 변경 | [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) 3 장, `cmake/MathorytaModuleGraph.cmake` |
| 코드 작성 규칙 | [docs/CODING_STANDARDS.md](docs/CODING_STANDARDS.md) |
| 패키징 · 의존성 · Axiontela 버전 | [docs/DEPENDENCIES.md](docs/DEPENDENCIES.md) |
| 남은 일 · 버전 계획 · 플랫폼 상태 | [docs/roadmap/ROADMAP.md](docs/roadmap/ROADMAP.md), [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md) |
| 성능 수치 | [docs/performance/BENCHMARK_RESULTS.md](docs/performance/BENCHMARK_RESULTS.md) |

## 3. 탐색에서 제외할 경로

`build/` `out/` (생성물 · 패키지), `tests/third_party/` (doctest — 읽지 않는다), Axiontela 캐시 (`%LOCALAPPDATA%/axiontela`, `~/.cache/axiontela`).
모듈 하나를 고칠 때는 `include/mathoryta/<module>/`, `src/<module>/`, `tests/unit/test_<module>*.cpp` 만 보면 된다.

## 4. 모듈 (v0.1.0)

| 모듈 | 디렉터리 | 책임 | 의존 |
|---|---|---|---|
| Base | `base` | MathError/MathResult · 개념 · NumericTraits · Tolerance · PrecisionPolicy · 합 · 버전 | Axiontela::Base |
| Algebra | `algebra` | Polynomial · 1~3 차 방정식 | Base |
| LinearAlgebra | `linalg` | Fixed/Dynamic Vector · Matrix · 뷰 · 연산 커널 · 가우스 소거 · Axiontela 변환 | Base, Axiontela::Math |
| Geometry | `geometry` | 기본 도형 · 최근접점 · 거리 · 교차 · 넓이/부피 · 다각형 · 술어 · 좌표계 | Base, LinearAlgebra |
| Statistics | `statistics` | 기술 통계 · 누적 통계 · 히스토그램 · 상관 · 단순 회귀 | Base, LinearAlgebra |

미래 모듈 (Numerical · Probability · Optimization · Transform · Special · Combinatorics · SIMD · Parallel) 은 **만들지 않는다** —
ROADMAP 에만 있다. 빈 디렉터리 · 타깃 · CMake 옵션을 미리 추가하지 않는다.

## 5. 빌드 · 시험 (Windows 는 `build.cmd` 가 vcvars 를 불러 준다)

```
build.cmd --preset windows-msvc                         # 구성 (Axiontela 0.1.0 패키지를 잠금 파일로 받는다)
build.cmd --build --preset windows-msvc-debug
build.cmd ctest --preset windows-msvc-debug             # -L unit|accuracy|regression|stress|deps|examples
cmake --preset linux-gcc && cmake --build --preset linux-gcc-debug && ctest --preset linux-gcc-debug
```
패키지: `cmake -DPRESET=windows-msvc -P tools/package.cmake` (Debug · Release 먼저 빌드) →
소비자 검증: `cmake "-DPACKAGE_DIR=out/packages/Mathoryta-0.1.0-windows-x64-msvc" -P tools/test_consumer.cmake`.

## 6. 규칙 (요약 — 상세는 CODING_STANDARDS.md)

- Axiontela 에 있는 것을 다시 만들지 않는다 (Vec/Mat4/Quat · Error · Random · Memory · Task). 표준 라이브러리에 있는 것도 (`std::gcd` · `std::complex` · `std::lerp`).
- 입력 · 수치 실패는 `MathResult<T>`, 프로그래머 오류 (동적 연산자 차원 불일치) 는 `MATHORYTA_EXPECTS` (중단). 예외를 던지지 않는다.
- 컴파일된 알고리즘은 `src/` 에서 float · double · long double 로 명시적 인스턴스화하고 헤더에 `extern template`.
- **허용 오차는 이론 한계에서 유도한다.** 시험이 실패하면 허용 오차를 넓히거나 시험을 지우지 말고, 구현 · 기준값 · 한계 유도 중 무엇이 틀렸는지 확인한다 (DEVELOPMENT_LOG 에 기록).
- 측정하지 않은 성능 · 다른 라이브러리 대비 우위를 문서에 쓰지 않는다. 검증하지 않은 플랫폼은 "미검증".
- 원격 Push · PR 병합 · Release 공개는 사용자 승인 없이 하지 않는다. 사용자의 기존 변경을 지우지 않는다.
- 공개 API · 동작이 바뀌면 `docs/API.md` · `CHANGELOG.md` 를 같은 변경에서 고친다. 회귀 해시가 바뀌면 이유를 CHANGELOG 에 적는다.
