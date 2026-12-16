# 의존성 · 패키지

## 1. 의존성

| 이름 | 버전 | 쓰는 곳 | 연결 | 라이선스 |
|---|---|---|---|---|
| Axiontela | **0.1.0 정확히** (`mathoryta.lock.json` — 플랫폼별 SHA-256) | Base (Axiontela::Base), LinearAlgebra (Axiontela::Math). 시험 · 벤치마크: Axiontela::Random | 정적, PACKAGE · SYSTEM · SOURCE | MIT |
| C++ 표준 라이브러리 (C++23, `std::expected`) | MSVC STL 14.44 에서 확인 | 전부 | | 컴파일러에 딸림 |
| doctest | 2.5.0 (`tests/third_party/doctest`, 라이선스 동봉) | **시험 전용** — 패키지에 들어가지 않는다 | 헤더 | MIT |

비교 대상 라이브러리 (Eigen · BLAS/LAPACK · OpenBLAS · oneMKL · GSL · Boost.Math · FFTW) 는 런타임 · 빌드 의존성이 **아니다**. 벤치마크 비교에 쓸 때는 라이선스 (GSL 은 GPL, FFTW 는 GPL/상용) 를 확인하고 벤치마크 전용 선택 의존성으로만 추가한다 (v0.1 에는 없음).

## 2. Axiontela 를 찾는 방법 (`MATHORYTA_AXIONTELA_MODE`)

| 모드 | 동작 | 쓰는 곳 |
|---|---|---|
| `PACKAGE` (기본) | 잠금 파일의 URL 에서 공개 패키지를 받아 SHA-256 검증 후 캐시에 풀고 `find_package(... EXACT)` | Windows MSVC · Linux GCC · macOS (공개 패키지가 있는 플랫폼) |
| `SYSTEM` | 이미 설치된 Axiontela 를 `find_package` (CMAKE_PREFIX_PATH · Axiontela_DIR) | 오프라인 · 사내 미러 |
| `SOURCE` | `MATHORYTA_AXIONTELA_SOURCE_DIR` 의 체크아웃을 `add_subdirectory` | Linux Clang (공개 패키지 없음), Axiontela 개발 중 연동 |

- 어느 모드든 **연결된 버전이 잠금 파일과 정확히 같아야** 구성이 진행된다 (`CMakeLists.txt`). SOURCE 모드는 체크아웃의 `project(VERSION)` 을 비교한다 — 로컬 0.2.0 작업 트리로는 구성이 실패한다 (의도된 동작, v0.1.0 태그를 체크아웃해 쓴다).
- 캐시: `AXIONTELA_CACHE_DIR` (캐시 변수 · 환경 변수). 기본 Windows `%LOCALAPPDATA%/axiontela/cache`, 그 밖 `~/.cache/axiontela`. 이미 검증된 패키지는 다시 받지 않는다 (`.verified-<sha>` 표식).
- **오프라인 빌드**: 캐시에 패키지가 있으면 네트워크 없이 구성된다. 처음부터 오프라인이면 `SYSTEM` 모드 또는 캐시 디렉터리에 아카이브를 미리 둔다 (`<cache>/Axiontela/0.1.0/<platform>/<archive>`).
- SHA-256 이 맞지 않으면 아카이브를 지우고 실패한다 (자동으로 다른 버전을 받지 않는다).

## 3. 고정 · 갱신 규칙

- Axiontela 버전은 잠금 파일로만 바꾼다. 최신 버전을 자동으로 받지 않는다. 되돌리려면 잠금 파일을 되돌린다.
- Axiontela MINOR 가 바뀌면 ABI 태그가 바뀐다 → Mathoryta 도 MINOR 를 올리고 다시 패키징한다.
- `cmake/AxiontelaDependency.cmake` 는 Sonoryta 의 같은 파일에서 복사했고, 한 가지를 고쳤다: 함수 범위의 `Axiontela_VERSION` 을 호출자에게 전달한다 (이전에는 버전 검사가 PACKAGE 모드에서 조용히 건너뛰어졌다). 원본 저장소에도 반영을 제안한다.

## 4. 바이너리 패키지

이름: `Mathoryta-<version>-<os>-<arch>-<compiler>` (예: `Mathoryta-0.1.0-windows-x64-msvc`, 공유 라이브러리 빌드는 `-shared` 접미사). 플랫폼 ID 는 Axiontela 와 같은 규칙.

```
Mathoryta-0.1.0-windows-x64-msvc/
├── include/mathoryta/…               공개 헤더 + 생성된 base/Version.hpp
├── lib/Mathoryta<Module>.lib          Release
├── lib/Mathoryta<Module>d.lib         Debug (접미사 d)
├── lib/cmake/Mathoryta/               MathorytaConfig · ConfigVersion (SameMinorVersion) · Targets(-debug/-release)
│                                      mathoryta.lock.json · AxiontelaDependency.cmake
├── docs/                              API · QUICKSTART · DEPENDENCIES · ARCHITECTURE
├── README.md · CHANGELOG.md · LICENSE · THIRD_PARTY_NOTICES.md
├── manifest.json                      버전 · 커밋 · 플랫폼 · 컴파일러 · ABI · 런타임 · 모듈 · Axiontela 정확한 버전과 패키지 SHA · 라이브러리별 SHA
└── checksums.sha256                   모든 파일의 SHA-256
Mathoryta-0.1.0-windows-x64-msvc-symbols.zip   컴파일 PDB (Debug · Release)
*.zip.sha256                                   아카이브 체크섬
```

- **Axiontela 는 패키지에 넣지 않는다.** `MathorytaConfig.cmake` 가 찾는 순서: ① 이미 있는 `Axiontela::Base` 타깃 (버전이 다르면 실패) → ② `find_package(Axiontela 0.1.0 EXACT)` → ③ 동봉된 잠금 파일로 PACKAGE 모드. ③ 을 끄려면 `-DMATHORYTA_RESOLVE_AXIONTELA=OFF`.
- **호환성 검사**: 다른 버전의 Axiontela 가 이미 연결된 프로젝트에서 `find_package(Mathoryta)` 는 실패한다 (`tests/consumer/mismatch` 음성 시험). 링크 단계에서는 ABI 인라인 네임스페이스와 MSVC `detect_mismatch` 가 다른 MINOR 를 막는다.
- **CRT**: MSVC 는 동적 런타임 (`/MD`, `/MDd`) — Axiontela 0.1.0 패키지와 같다. `MATHORYTA_MSVC_STATIC_RUNTIME=ON` 은 Axiontela 도 정적 런타임이어야 하며 공개 Axiontela 패키지와는 섞을 수 없다.
- **컴파일러 호환성**: 패키지는 그것을 만든 컴파일러 계열 (MSVC 19.4x · GCC · Clang · Apple Clang) 의 같은 표준 라이브러리 ABI 에서 쓴다. C++23 `std::expected` 가 공개 API 에 있으므로 C++23 이 필요하다.
- **공유 라이브러리**: `BUILD_SHARED_LIBS=ON` (프리셋 `windows-msvc-shared`) 빌드는 Windows 에서 `WINDOWS_EXPORT_ALL_SYMBOLS` 로 만든다. v0.1 의 공식 배포는 정적이며, 공유 빌드는 빌드 · 시험만 확인한다 (C ABI · 동적 패키지는 v0.9).

## 5. 패키지 만들기 · 검증

```
build.cmd --preset windows-msvc
build.cmd --build --preset windows-msvc-debug
build.cmd --build --preset windows-msvc-release
cmake -DPRESET=windows-msvc -P tools/package.cmake                       # → out/packages/
cmake "-DPACKAGE_DIR=out/packages/Mathoryta-0.1.0-windows-x64-msvc" -P tools/test_consumer.cmake
```

`test_consumer.cmake`: 체크섬 전부 확인 → 구현 소스가 섞이지 않았는지 → `tests/consumer` (전체 SDK + 모듈 단위 소비자 3 개, 경고를 오류로) 와 `packaging/consumer` (하류 템플릿) 를 Debug · Release 로 빌드 · 실행 → 다른 Axiontela 버전 거부 음성 시험.
(PowerShell 에서는 `-D…=…` 인자를 따옴표로 감싼다 — 점이 있으면 인자가 나뉜다.)
