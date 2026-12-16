# Axiontela 분석 (Mathoryta v0.1.0 착수 시점, 2026-12-16)

목적: Axiontela 가 이미 제공하는 것을 중복 구현하지 않고, 실제로 배포된 패키지만 의존하기 위해.

## 1. 배포 상태와 의존 버전 결정

| 항목 | 확인 내용 |
|---|---|
| 공개 릴리스 | GitHub `blackvrice/Axiontela` 의 **v0.1.0** (2026-12-08) 이 유일한 공개 릴리스 |
| 공개 바이너리 | `windows-x64-msvc` · `linux-x64-gnu` · `macos-arm64-appleclang` (Debug + Release 정적, manifest · SHA-256) |
| 로컬 저장소 | 착수 시 0.2.0 작업 중 (커밋되지 않은 변경). 같은 날 재확인: `release: 0.3.0 — Threading & Task System` 커밋이 `origin/main` 에 Push 됨, **그러나 v0.3.0 태그 · GitHub 릴리스 · 바이너리 패키지는 없음** — 사용하지 않음 · 수정하지 않음 |
| 초기 목표 | 명세는 v0.3.0 을 초기 연동 목표로 했으나 배포되지 않았다 (소스만 main 에 있음, 2026-12-16 확인) |
| **결정** | **Axiontela 0.1.0 정확히** 고정 (`mathoryta.lock.json`, 플랫폼별 SHA-256) |
| 패키지 manifest | `gitCommit f477dc12…`, MSVC 19.44.35230, C++23, ABI 태그 0.1, `/MD`, 정적, 18 모듈 |

0.3.0 (또는 이후 버전) 이 태그 · 패키지로 배포되면 잠금 파일을 바꿔 올린다 — ABI 태그가 바뀌므로 Mathoryta MINOR 도 올리고, 0.3.0 의 API 변경을 다시 분석한다 (커밋 메시지상 work stealing · deterministic 모드 · parallelReduce/Transform · TaskGraph — v0.8 Parallel 에 직접 관련, 헤더는 아직 검토하지 않음). 이 문서의 2 장 표는 0.1.0 패키지 기준이다.

## 2. 기능별 분석 (0.1.0 패키지 헤더 기준)

| 영역 | Axiontela 0.1.0 | Mathoryta 의 대응 |
|---|---|---|
| 기본 자료형 | `base/Types.hpp`: i8..u64 · f32 · f64 · usize | 재사용 (`mathoryta::f32` … 는 별칭) |
| Error / Result | `Error{code, message, context, systemCode}`, `Result<T> = std::expected<T, Error>`, ErrorCode 고정 | **재사용하되 별도 MathError**: Error 는 std::string 두 개 (할당) 라 뜨거운 경로에 부적합. `toAxiontelaError/Result` 로 변환, ErrorCode 재사용 |
| ABI 버전 | `axiontela::inline abi_v0_1`, `#pragma detect_mismatch` | 같은 방식 (`mathoryta::inline abi_v0_1`) |
| Vec2 · Vec3 · Vec4 · Quat · Mat4 | float 전용, Mat4 열 우선 (`columns[4]`), `at(row, col)` 읽기 전용, `inverse()` optional, `determinant()` | **대체하지 않음**. `AxiontelaInterop.hpp` 로 FixedVector/FixedMatrix 와 변환 (저장 순서 변환 포함) |
| MathUtil | lerp · clamp · radians/degrees (f32) | 일반 실수형 `toRadians/toDegrees` 만 Geometry 에 (f32 전용이라). 그 밖에는 `std::lerp` · `std::clamp` |
| Random | `CounterRng(seed)` 헤더 전용, 정수 수열 플랫폼 무관, `unitF32` 만 (double 없음) | 시험 · 벤치마크가 사용. 확률 모듈 (v0.4) 은 엔진을 외부에서 받는 구조로 — double 균등 분포는 `nextU64() >> 11` 로 만든다 |
| Memory | Arena · Pool · TrackingResource (`std::pmr::memory_resource`) | `pmr::DynamicVector/Matrix` 가 그대로 사용 가능 (별도 할당자 없음) |
| Collections | SmallVector · FixedString · RingBuffer · SparseSet | v0.1 에서 쓸 곳 없음 |
| Task | `JobSystem` · `JobGroup` · `parallelFor(jobs, count, minPerChunk, fn)` | v0.8 Parallel 모듈의 기반 (독립 스레드 풀을 만들지 않는다) |
| Threading | SpinLock · SpscQueue · 스레드 이름 | v0.8 |
| System | `CpuInfo{vendor, brand, logicalCores, physicalCores, cacheLineBytes}` | **SIMD 기능 플래그가 없다** — v0.7 SIMD 실행 시 분기에 필요. Axiontela 에 추가를 요청하거나 (선호) Mathoryta 내부 감지 (최후) — ROADMAP 결정 대기 |
| SIMD 공통 기반 | 없음 | v0.7 에서 다시 확인 |
| CMake 모듈 시스템 | `Axiontela::<Module>`, 모듈 그래프 파일, Random · Time 은 INTERFACE | 같은 구조: `cmake/MathorytaModuleGraph.cmake`, `Mathoryta::<Module>` + `Mathoryta::Math` |
| 바이너리 패키지 규격 | `Axiontela-<ver>-<os>-<arch>-<compiler>`, Debug(d)+Release, PDB 별도, manifest.json format 1, checksums.sha256 | 같은 규격 (`tools/package.cmake`) + `dependencies` 에 Axiontela 정확한 버전 · 패키지 SHA |
| 의존성 잠금 | Sonoryta 가 쓰는 `AxiontelaDependency.cmake` (PACKAGE · SYSTEM · SOURCE, SHA-256, 캐시) | 복사해 사용 (`cmake/AxiontelaDependency.cmake`) — 버전 변수를 호출자에게 전달하도록 한 줄 수정 (DEVELOPMENT_LOG 2026-12-16) |

## 3. 결론

- Mathoryta 가 직접 연결하는 Axiontela 모듈은 **Base** (오류 · 자료형) 와 **Math** (상호 운용) 둘뿐이다. 시험 · 벤치마크는 Random 을 쓴다.
- Axiontela 에 없는 것: 일반 차원 벡터/행렬, 분해, 통계, 다항식, 기하 질의, SIMD 감지 — Mathoryta 가 담당 (SIMD 감지 제외, 위 참고).
- 플랫폼: Axiontela 0.1.0 에 **linux clang 패키지가 없다** → linux-clang 프리셋은 SOURCE 모드 (v0.1.0 태그 체크아웃) 를 쓴다.
