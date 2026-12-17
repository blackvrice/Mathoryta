# Development log

결정 · 발견 · 검증 결과를 시간 순으로 남긴다. 실행하지 못한 검증은 "미검증" 으로 적는다.

## 2026-12-16 — v0.1.0 Mathematics Foundation

### 착수 상태

- `E:\source\Mathoryta` 는 비어 있었다 (기존 소스 없음). `git init` 만 했고 **커밋은 아직 없다** (사용자 승인 대기) — 그래서 빌드 정보의 git commit 은 `unknown`.
- 관련 저장소는 읽기만 했다: Axiontela (로컬 0.2.0 작업 트리, 커밋되지 않은 변경 있음 — 건드리지 않음), Sonoryta (패키징 스크립트 · `AxiontelaDependency.cmake` 참고).

### 결정

1. **Axiontela 0.1.0 고정** — 명세의 초기 목표 v0.3.0 은 존재하지 않고 공개 릴리스는 0.1.0 뿐 (docs/analysis/AXIONTELA_ANALYSIS.md).
2. **MathError 를 따로 둔다** — `axiontela::Error` 는 std::string 두 개 (할당). 변환 함수로 경계에서 통합.
3. **v0.1 모듈 5 개만** (Base · Algebra · LinearAlgebra · Geometry · Statistics). SIMD · Parallel 옵션 · 타깃은 만들지 않았다 (명세: 구현하지 않은 기능을 노출하지 않음).
4. **동적 연산자는 중단, 이름 있는 함수는 MathResult** — NUMERICS.md 1 장.
5. **정확한 0 피벗만 특이** (LAPACK 규약) + 선택적 `pivotTolerance`.
6. 통계 공개 API 는 범위 템플릿 → 컴파일된 span 함수 (바이너리 재사용 + 편의).

### 문제와 해결 (허용 오차를 넓히거나 시험을 지운 적 없음)

| 문제 | 원인 | 해결 |
|---|---|---|
| float Neumaier 합 2²⁰ 개 시험 실패 (상대 6.7e-5) | 구현 버그가 아니라 보상 합의 실제 한계 2ε\|S\| + O(nε²)Σ\|부분합\| — 시험의 기대가 틀림 | 시험을 2¹⁴ float + 2²⁰ double 로 바꾸고 `Policy.hpp` 의 한계 문서를 정확한 식으로 고침 |
| 표본 첨도 기준값 불일치 (−2.0429 vs 구현 −2.0986) | 기준값을 SciPy 출력이라며 **기억에서** 적은 것이 틀림 | 유리수 (`fractions.Fraction`) 로 중심 모멘트를 정확히 계산해 −2.098602258096087 확인 → 구현이 맞음, 기준값 교체 · 근거 주석. 규칙 추가 (CODING_STANDARDS 4 장) |
| 통계 정확도 시험 실패 (평균 오차 5.7e-9 > 한계 8.9e-10) | MSVC 의 long double = double 이라 "long double 기준값" 이 순서 합 double 이었다 — 틀린 쪽은 기준값 | 데이터를 정확한 2 진 격자 (10⁶ + k·2⁻¹⁶) 에 두고 정수 합으로 정확한 기준 계산. 결과: 평균 오차 0, 분산 1.5e-15 |
| Welford 분산이 2-패스 한계를 넘음 (1.15e-11 > 1e-10·s²) | 시험이 갱신 알고리즘에 2-패스 한계를 잘못 적용. 갱신 알고리즘 한계는 nκε (Chan 등 1983) | 각 알고리즘의 문헌 한계로 시험 분리, 헤더 · NUMERICS.md 에 정확도 차이 문서화 |
| 스트레스 시험 중단 (`expected::error()` on value) | 시험이 "mean 에 NaN → NonFiniteInput" 을 기대했으나 문서화된 정책은 산술 통계 NaN 전파 | 시험을 문서 정책에 맞춤 (구현 변경 없음) |
| MSVC C4723 (0 나눗셈 가능) — 결정론 Release `/WX` | 가드로 막힌 경로를 최적화기가 리터럴 입력으로 상수 접기 — 거짓 양성 | 시험 대상에만 `/wd4723` (라이브러리는 그대로) |
| 소비자 시험: `Axiontela_VERSION` 이 비어 있음 | `axiontela_dependency` 는 function — 내부 find_package 의 버전 변수가 호출자에게 안 보임. **그 결과 Mathoryta 자신의 "연결 버전 = 잠금 버전" 검사가 PACKAGE 모드에서 조용히 건너뛰어지고 있었다** | 함수에서 `PARENT_SCOPE` 로 전달 (SOURCE 모드는 하위 프로젝트 버전), 상위 검사를 필수로 (버전을 모르면 실패). Sonoryta 원본에도 같은 문제가 있을 수 있다 — 반영 제안 |
| 매니페스트 gitCommit 이 `HEAD` | 커밋 없는 저장소에서 `git rev-parse HEAD` 가 "HEAD" 를 출력 | `rev-parse --verify -q HEAD` |
| 심볼 아카이브에 Release PDB 없음 | Release 는 `/Zi` 없음 | 라이브러리 타깃에 `MSVC_DEBUG_INFORMATION_FORMAT` (Debug · Release) |
| 첫 빌드의 PDB API 오류 (C1090) | mspdbsrv 일시 장애 (작업 중단 후) | 재빌드로 해결 — 코드 문제 아님 |

### 검증 결과 (Windows 11, MSVC 19.44.35228, i7-14700K)

| 구성 | 결과 |
|---|---|
| `windows-msvc` Debug | 13/13 통과 (단위 5 · 정확도 · 회귀 · 스트레스 · 의존 그래프 · 예제 4) + 헤더 단독 컴파일 |
| `windows-msvc` Release | 13/13 통과 |
| `windows-msvc-deterministic` Release | 13/13 통과 — 회귀 해시 4 개 고정 · 비교, Debug 비결정론 빌드와 해시 동일 |
| `windows-msvc-asan` Debug | 13/13 통과 (ASan 보고 없음) |
| `windows-msvc-shared` Debug | 13/13 통과 (DLL) |
| 패키지 `Mathoryta-0.1.0-windows-x64-msvc` | 생성 (zip 1.4 MB + PDB zip), 파일 58 개 체크섬 |
| 외부 소비자 (`tools/test_consumer.cmake`) | 통과: 체크섬 · 구현 소스 없음 · tests/consumer 4 개 · packaging/consumer, Debug · Release, Axiontela 9.9.0 충돌 음성 시험 |
| 벤치마크 | 실행 · 기록 (docs/performance/BENCHMARK_RESULTS.md) |
| `windows-msvc-source` (Axiontela SOURCE 모드) | 로컬 Axiontela (0.3.0) 로 구성 → "Axiontela 0.3.0 found, mathoryta.lock.json pins 0.1.0" 으로 **거부됨** (의도대로). v0.1.0 체크아웃으로 SOURCE 빌드는 미검증 |

### Axiontela 0.3.0 발견 (같은 날)

SOURCE 모드 확인 중 로컬 Axiontela 가 0.3.0 이 된 것을 발견했다. `release: 0.3.0` 커밋이 `origin/main` 에 Push 되어 있으나 **v0.3.0 태그 · GitHub 릴리스 · 바이너리 패키지는 없다** (원격 태그는 v0.1.0 뿐). 명세 ("배포되지 않은 패키지를 사용하지 않는다") 에 따라 0.1.0 고정을 유지한다. 0.3.0 이 배포되면 갱신 (ROADMAP "의존성 갱신 대기").

### 미검증 · 남은 일

- Linux Clang, macOS: 미검증. Linux GCC 는 아래 2026-12-17 컨테이너 검증. GitHub Actions 워크플로는 Push 하지 않아 실행된 적 없음.
- TSan (v0.1 은 단일 스레드라 대상 코드 없음), clang-tidy 정적 분석: 미실행.
- 벤치마크 재현성 (스레드 고정 · 반복 실행), 메모리 · 할당 계측, 외부 라이브러리 비교: 미측정.
- 패키지 안의 문서 일부는 저장소 상대 링크 (`../packaging/consumer`, `docs/roadmap/…`) 를 가리켜 패키지 단독으로는 깨진다 — v0.1.x 에서 정리.
- Sonoryta 의 `AxiontelaDependency.cmake` 버전 전달 문제 보고 (다른 저장소라 수정하지 않음).

## 2026-12-17 — Linux GCC 검증 (Docker)

환경: `ubuntu:24.04` 컨테이너, GCC 14.2.0, CMake 3.28.3, Ninja. 저장소를 읽기 전용으로 마운트해 복사한 뒤 빌드. Axiontela 는 공개 `linux-x64-gnu` 패키지 (PACKAGE 모드, SHA-256 일치).

| 구성 | 결과 |
|---|---|
| `linux-gcc` Debug | 13/13 통과 |
| `linux-gcc` Release | 처음 **빌드 실패** → 수정 후 13/13 통과 |
| 결정론 Release (`-ffp-contract=off -fno-fast-math`, `-Werror`) | 13/13 통과, 회귀 해시 4 개가 **MSVC 와 비트 동일** |
| `linux-gcc-asan` (ASan + UBSan) Debug | 13/13 통과, 보고 없음 |
| 패키지 `Mathoryta-0.1.0-linux-x64-gnu.tar.gz` | 생성, 58 파일 체크섬 |
| 외부 소비자 | 통과 (tests/consumer 4 · packaging/consumer, Debug · Release, 버전 충돌 음성 시험) |

### 문제와 해결

| 문제 | 원인 | 해결 |
|---|---|---|
| GCC 14 `-O3 -Werror`: `Polynomial.hpp:53 array subscript 5 is outside array bounds of 'double [4]'` (`p.coefficient(5)` 시험) | 거짓 양성. `coefficient` 는 `i < size()` 가드 뒤에만 접근하지만, 인라인된 생성 (4 원소 할당) 과 달리 크기를 줄이는 `trimExactZeros` 는 컴파일된 함수라 GCC 가 가드 분기의 도달 불가를 증명하지 못한다. 사용자 코드에서도 같은 경고가 날 수 있으므로 시험 쪽 억제는 부적절 | `coefficient` 정의를 `src/algebra/Polynomial.cpp` 로 옮김 (명시적 인스턴스화 대상). 동작 · ABI 기호 변화 외 공개 API 동일. Windows Debug · Release 재검증 13/13 |
| 소비자 구성 실패 (`project()`) | 컨테이너에 `g++-14` 만 있고 `g++` 가 없었음 — `linux-gcc` 프리셋이 `g++` 를 지정. 환경 문제 (GitHub 러너에는 `g++` 있음) | 컨테이너에서 `g++` → `g++-14` 링크 후 통과 |
| 첫 컨테이너 실행이 Debug 시험 뒤 종료 (exit 4) | 작업 중단 (호스트 측) — 로그상 실패 없음 | 다시 실행 |
