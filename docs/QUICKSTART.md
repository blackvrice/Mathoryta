# Quickstart

## 1. 바이너리 패키지로 쓰기 (권장)

1. `Mathoryta-0.1.0-<platform>.zip` (또는 `.tar.gz`) 을 받아 `checksums.sha256` 와 함께 푼다.
2. 프로젝트:

```cmake
cmake_minimum_required(VERSION 3.28)
project(App LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
find_package(Mathoryta 0.1 CONFIG REQUIRED)
add_executable(app main.cpp)
target_link_libraries(app PRIVATE Mathoryta::LinearAlgebra Mathoryta::Statistics)   # 또는 Mathoryta::Math
```

```
cmake -S . -B build -DCMAKE_PREFIX_PATH=<풀어 둔 Mathoryta 폴더>
cmake --build build --config Release
```

Axiontela 0.1.0 은 따로 설치하지 않아도 된다 — 패키지에 든 잠금 파일로 SHA-256 을 검증해 받아 캐시한다 ([DEPENDENCIES.md](DEPENDENCIES.md)).
이미 Axiontela 를 쓰는 프로젝트는 **같은 0.1.0** 이어야 한다 (다르면 구성이 실패한다). 최소 예: [packaging/consumer](../packaging/consumer).

## 2. 소스에서 빌드

| 플랫폼 | 명령 |
|---|---|
| Windows (MSVC, Ninja) | `build.cmd --preset windows-msvc` → `build.cmd --build --preset windows-msvc-release` → `build.cmd ctest --preset windows-msvc-release` |
| Linux GCC | `cmake --preset linux-gcc && cmake --build --preset linux-gcc-release && ctest --preset linux-gcc-release` |
| Linux Clang | Axiontela v0.1.0 을 `../Axiontela` 에 체크아웃 후 `cmake --preset linux-clang …` (SOURCE 모드) |
| macOS | `cmake --preset macos-appleclang …` |

`build.cmd` 는 Visual Studio 개발자 환경 (vcvars64) 을 불러 cmake/ctest 를 실행한다. 요구: CMake 3.28+, Ninja, C++23 컴파일러 (MSVC 19.44 · GCC 14 · Clang 18 이상 목표 — Windows MSVC · Linux GCC 14 외에는 미검증).

| 옵션 | 기본 | 뜻 |
|---|---|---|
| `MATHORYTA_BUILD_TESTS` · `_EXAMPLES` · `_BENCHMARKS` | 최상위 프로젝트일 때 ON | 시험 · 예제 · 벤치마크 |
| `MATHORYTA_ENABLE_SANITIZERS` | OFF | ASan + UBSan (MSVC 는 ASan) |
| `MATHORYTA_ENABLE_TSAN` | OFF | ThreadSanitizer (v0.1 은 단일 스레드 — 향후 Parallel 대비) |
| `MATHORYTA_ENABLE_DETERMINISTIC` | OFF | FMA 축약 없는 컴파일 (NUMERICS.md 6 장) |
| `MATHORYTA_WARNINGS_AS_ERRORS` | OFF (프리셋은 ON) | 경고를 오류로 |
| `MATHORYTA_INSTALL` | ON | 설치 규칙 |
| `BUILD_SHARED_LIBS` | OFF | 공유 라이브러리 |
| `MATHORYTA_AXIONTELA_MODE` | PACKAGE | PACKAGE · SYSTEM · SOURCE |

## 3. 첫 코드

```cpp
#include <mathoryta/Mathoryta.hpp>
#include <cstdio>

int main() {
    using namespace mathoryta;

    // 고정 크기 — 할당 없음, constexpr
    constexpr FixedVector<double, 3> a{1, 0, 0}, b{0, 1, 0};
    static_assert(cross(a, b) == FixedVector<double, 3>{0, 0, 1});

    // 동적 크기 — 실패는 MathResult
    DynamicMatrix<double> m(2, 2, {2, 1, 1, 3});
    if (auto inv = inverse(m)) {
        std::printf("inv(0,0) = %g\n", (*inv)(0, 0));
    } else {
        std::printf("%s\n", describe(inv.error()).c_str());
    }

    // 외부 열 우선 버퍼를 복사 없이
    float gl[16] = {/* … */};
    auto view = MatrixView<const float>::columnMajor(gl, 4, 4);

    // 통계 — NaN 정책: 산술은 전파, 순서 통계는 오류
    std::vector<double> data{1.5, 2.5, 2.0, 8.0};
    std::printf("mean %g median %g\n", *mean(data), *median(data));
}
```

예제 전체: [examples/](../examples) (`linear_system` · `statistics_summary` · `geometry_queries` · `polynomial_roots`). API 는 [API.md](API.md).
