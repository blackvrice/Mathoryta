# Mathoryta 아키텍처

## 1. 위치와 책임

```text
Application / Nova / Sandbox
            |
Scientific / ML / Signal Processing / Vision / Robotics
            |
         Compute
            |
        Mathoryta      ← 범용 고급 수학 · 수치 알고리즘 (CPU)
            |
        Axiontela      ← 기본 자료형 · Error · Vec/Mat4/Quat · Memory · Task · Random
            |
    C++ 표준 라이브러리 / OS
```

개념적 의존 방향이다. Mathoryta 는 위쪽 SDK 를 include · 링크하지 않는다 (`tools/check_module_deps.cmake` 가 이름 · include 를 검사).

| SDK | 담당 | Mathoryta 와의 경계 |
|---|---|---|
| Axiontela | 기본 자료형 · 기본 수학 (Vec/Mat4/Quat) · 메모리 · 스레드 · Task | Mathoryta 가 사용. 그 형식을 대체하지 않고 변환만 제공 |
| **Mathoryta** | 범용 대수 · 선형대수 · 기하 질의 · 통계 · (계획) 수치해석 · 확률 · 최적화 · 변환 · 특수 함수 · 조합론 | — |
| Compute SDK | CPU/GPU/NPU 실행 · 장치 관리 | Mathoryta 를 사용할 수 있다. Mathoryta 는 GPU/NPU 에 의존하지 않는다 |
| Scientific Computing | PDE · FEM · 전문 시뮬레이션 | Mathoryta 의 분해 · 해법 위에 |
| Signal Processing | 필터 · 스펙트럼 파이프라인 | Mathoryta 의 FFT (v0.6) 위에 |
| Machine Learning | 텐서 · 신경망 · 자동 미분 · 학습 | Mathoryta 의 최적화 (v0.5) 를 쓸 수 있다 |
| Data Processing | 데이터프레임 · 파이프라인 | Mathoryta 통계는 연속 범위만 받는다 |
| Dynamoryta | 물리 · 충돌 월드 · 강체 | Mathoryta 는 순수 기하 질의만 |
| Navoryta · Cognoryta · Security | 경로 탐색 · AI · 암호 | 암호용 수론은 Mathoryta 범위 밖 |

## 2. 설계 원칙 (v0.1 에서의 적용)

| 원칙 | 적용 |
|---|---|
| 모듈 단위 독립 사용 | 모듈마다 정적 라이브러리 + 타깃. 단위 시험 실행 파일이 그 모듈만 링크해 확인 |
| 순환 의존 금지 | 모듈 그래프는 위상 순서로만 선언 (검사 스크립트) |
| Scalar 기준 구현 | 명시적 SIMD 없음. 컴파일러 자동 벡터화만 (v0.7 에서 runtime dispatch + scalar fallback) |
| 할당 최소화 | 고정 크기 형식은 인라인 · constexpr. 뷰 커널 (`…Into`) 은 할당 없음. 동적 형식은 할당자 · `pmr` |
| 캐시 지역성 | 행 우선 저장, i-k-j 블록 행렬 곱 |
| 불필요한 복사 방지 | `VectorView` · `MatrixView` (보폭 · 열 우선) 로 외부 버퍼를 그대로 받는다 |
| 컴파일타임 연산 | `FixedVector` · `FixedMatrix` 연산 대부분 constexpr (`static_assert` 시험) |
| 결정론 | 연산 순서 고정 · `MATHORYTA_ENABLE_DETERMINISTIC` · 회귀 해시 (NUMERICS.md 6 장) |
| 오류 · 안정성 정책 | `MathResult` · NaN 정책 · 특이 판정 규약 (NUMERICS.md) |
| 최소 외부 의존 | 런타임 의존은 Axiontela 와 표준 라이브러리뿐. doctest 는 시험 전용 |

## 3. 모듈 그래프 (`cmake/MathorytaModuleGraph.cmake` — 단일 출처)

```text
Base ──────────► Axiontela::Base
Algebra ───────► Base
LinearAlgebra ─► Base, Axiontela::Math
Geometry ──────► Base, LinearAlgebra
Statistics ────► Base, LinearAlgebra
Math (INTERFACE) ─► 위 전부
```

- 모듈 = `include/mathoryta/<dir>/` + `src/<dir>/` + 타깃 `Mathoryta::<Module>` (`Mathoryta<Module>` 라이브러리).
- 공개 헤더는 그래프의 의존 모듈 헤더 · 허용된 Axiontela 모듈 헤더만 include 한다. `src/<dir>/` 은 다른 모듈의 `src/` 를 include 하지 않는다.
- 공개 헤더는 OS 헤더 (`windows.h` …) · intrinsic 헤더 (`immintrin.h` …) 를 include 하지 않는다 (v0.7 SIMD 는 `src/` 안에서만).
- 새 모듈 추가 절차: 그래프 파일에 모듈 · 디렉터리 · 의존 추가 → 헤더 · 소스 · 단위 시험 → `docs/API.md` · `SOURCE_MAP.md` → `ctest -L deps`.

## 4. 헤더 · 바이너리 분리

| 종류 | 위치 | 예 |
|---|---|---|
| 헤더 전용 템플릿 (작고 인라인이 이득) | `include/` | FixedVector/Matrix 산술, 뷰, 기하 질의, 노름 |
| 컴파일된 알고리즘 (StandardReal 명시적 인스턴스화, 헤더에 `extern template`) | `src/` | gemm, LU 커널, Polynomial, 방정식, 통계 전부, 다각형 |
| 컴파일된 비템플릿 | `src/` | MathError 이름 · 변환, 버전 |

컴파일된 알고리즘을 float · double · long double 이 아닌 형식으로 부르면 `StandardReal` 제약 때문에 **컴파일 오류**가 난다 (링크 오류가 아니라).
통계 공개 API 는 `RealRange` 템플릿 (vector · array · span · DynamicVector …) 을 받아 `std::span` 으로 컴파일된 `detail::` 함수에 넘긴다.

## 5. 메모리 · 자료형

| 형식 | 저장 | 할당 | 비고 |
|---|---|---|---|
| `FixedVector<T, N>` | `std::array` 집합체 | 없음 | constexpr, 객체 위치에 따라 스택 · 힙 · 정적 |
| `FixedMatrix<T, R, C>` | 행 우선 `std::array` | 없음 | 집합체 초기화는 행 우선 순서 |
| `DynamicVector<T, Alloc>` | `std::vector<T, Alloc>` | 할당자 | `pmr::DynamicVector<T>` — Axiontela Arena · TrackingResource 사용 가능 |
| `DynamicMatrix<T, Alloc>` | 행 우선 연속 | 할당자 | `pmr::DynamicMatrix<T>` |
| `VectorView<T>` | (data, size, stride) | 없음 | 소유하지 않음, 수명은 호출자 책임 |
| `MatrixView<T>` | (data, rows, cols, rowStride, colStride) | 없음 | 행/열 우선 · 부분 행렬 · 전치 · 대각선, `toMdspan` (`__cpp_lib_mdspan` 있을 때) |

- **행 · 열 우선 구분**: 소유 형식은 모두 행 우선. 열 우선 외부 데이터는 `MatrixView::columnMajor` 로 복사 없이 본다. Axiontela `Mat4` (열 우선) 변환은 원소 (r, c) 의 값을 지킨다.
- **별칭 안전**: 원소 단위 `…Into` 는 출력이 입력과 *정확히 같은* 뷰면 제자리 허용, 부분 겹침은 `AliasingViolation`. `multiplyInto` · `transposeInto` 는 겹치면 `AliasingViolation` (몰래 임시를 만들지 않는다). 제자리 전치는 `transposeInPlace`.
- **SIMD 정렬**: v0.1 은 정렬을 요구하지 않는다 (std::allocator 기본 정렬). v0.7 에서 정렬 할당자 · 정렬되지 않은 경로를 함께 설계한다.
- `std::mdspan`: GCC 14 의 libstdc++ 에 없어 자체 `MatrixView` 를 쓴다 (같은 `layout_stride` 의미).

## 6. ABI · 버전

- 모든 공개 선언은 `mathoryta::inline MATHORYTA_ABI_NAMESPACE` (`abi_v0_1`) 안 — 다른 MINOR 의 바이너리를 섞으면 링크 오류.
- MSVC: `#pragma detect_mismatch("mathoryta_abi", MATHORYTA_ABI_TAG)` 로 링크 시점에 ABI 불일치를 명확한 오류로 보고한다. (결정론 빌드 여부는 섞어도 링크 가능하므로 검사하지 않는다 — `version().deterministicBuild` 로 확인.)
- `mathoryta::version()` (링크된 라이브러리) 과 헤더 매크로 비교 → 헤더 · 바이너리 불일치 확인. 연결된 Axiontela 버전도 기록.
- 0.x 호환 규칙: 같은 MAJOR.MINOR 만 호환 (`SameMinorVersion`). 1.0 부터 ABI 정책 확정 (ROADMAP).

## 7. 결정 기록 (요약)

| 결정 | 이유 |
|---|---|
| Axiontela 0.1.0 고정 (0.3.0 아님) | 0.1.0 만 공개 배포됨 (analysis/AXIONTELA_ANALYSIS.md) |
| 별도 `MathError` | `axiontela::Error` 는 할당이 있어 뜨거운 경로에 부적합. 변환 함수로 경계에서 통합 |
| 동적 연산자의 차원 불일치는 중단, 이름 있는 함수는 MathResult | 연산자 체인 (`a * b + c`) 의 가독성과 검사 가능한 경로를 모두 제공 |
| 정확한 0 피벗만 특이 (기본) | LAPACK 규약. 임의 허용치는 규모에 따라 틀린 결론을 낸다 — 사용자가 `pivotTolerance` 로 선택 |
| 행 우선 | C/C++ 관례 · 그래픽 이외 대부분의 데이터. 열 우선은 뷰로 |
| SIMD · Parallel 모듈을 만들지 않음 | 명세: 구현하지 않는 모듈 · 옵션을 활성 기능처럼 노출하지 않는다 |
| 분해 (LU · QR …) 를 공개하지 않음 | v0.2 범위. 내부 LU 는 detail 로 두어 v0.2 공개 API 를 자유롭게 설계 |
