# Mathoryta

크로스 플랫폼 고성능 범용 수학 SDK (C++23). 특정 게임 엔진 · 애플리케이션 · 운영체제에 종속되지 않는다.

- **버전** 0.1.0 — Mathematics Foundation · **라이선스** MIT · **의존성** [Axiontela](https://github.com/blackvrice/Axiontela) 0.3.0 (ABI `0.3`)
- **모듈** Base · Algebra · LinearAlgebra · Geometry · Statistics — 필요한 모듈만 링크하거나 `Mathoryta::Math` 로 전체를 쓴다
- **배포** 정적 바이너리 패키지 (Debug + Release, MSVC PDB 별도) · `find_package(Mathoryta 0.1 CONFIG)`

```cpp
#include <mathoryta/linalg/LinearAlgebra.hpp>
#include <mathoryta/statistics/Statistics.hpp>

mathoryta::DynamicMatrix<double> a(3, 3, {4, -2, 1, -2, 4, -2, 1, -2, 4});
auto x = mathoryta::solve(a, mathoryta::DynamicVector<double>{11, -16, 17});   // MathResult — 특이 행렬이면 오류
if (!x) { std::puts(mathoryta::describe(x.error()).c_str()); }

std::vector<double> samples{2, 4, 4, 4, 5, 5, 7, 9};
double sd = *mathoryta::standardDeviation(samples, mathoryta::VarianceKind::Population);   // 2
```

```cmake
find_package(Mathoryta 0.1 CONFIG REQUIRED)
target_link_libraries(app PRIVATE Mathoryta::LinearAlgebra Mathoryta::Statistics)
```

## 무엇이 있나 (v0.1.0)

| 모듈 | 내용 |
|---|---|
| Base | `MathResult<T>` / `MathError` (할당 없음, Axiontela `Error` 로 변환) · 숫자 개념 · `Tolerance` · `approxEqual` · `ulpDistance` · `PrecisionPolicy` (Fast · Balanced · Accurate) · 보상 / 쌍별 합 · 실행 시 버전 |
| Algebra | `Polynomial<T>` (Horner · 미분 · 적분 · 산술 · 장제법 · 3 차 이하 실근) · 안정적인 1 · 2 · 3 차 방정식 해법 |
| LinearAlgebra | `FixedVector` · `FixedMatrix` (인라인 · constexpr) · `DynamicVector` · `DynamicMatrix` (할당자 · `pmr`) · `VectorView` · `MatrixView` (보폭 · 행/열 우선 · 복사 없음) · 블록 행렬 곱 · 노름 · 부분 피벗 가우스 소거 (행렬식 · 역행렬 · 선형계 · 조건수) · 완전 피벗 계수 · Gram–Schmidt · Axiontela `Vec2/3/4` · `Quat` · `Mat4` 변환 |
| Geometry | 점 · 직선 · 반직선 · 선분 · 평면 · 삼각형 · 원/구 · AABB/사각형 · 타원 · 최근접점 · 거리 · 교차 (반직선-평면/구/AABB/삼각형 …) · 넓이 · 부피 · 무게중심 좌표 · 다각형 (넓이 · 둘레 · 중심 · 포함 · 볼록) · 방향 술어 · 극/구/원통 좌표 |
| Statistics | 평균 (가중 · 기하 · 조화) · 중앙값 · 최빈값 · 분위수 · 분산 (보정 2-패스) · 표준편차/오차 · 왜도 · 첨도 · z-점수 · 정규화 · 이동 평균 · 누적 통계 (Welford, merge) · 히스토그램 · 공분산 (행렬) · 피어슨 · 스피어만 · 단순 선형 회귀 |

분해 (LU · QR · Cholesky · SVD · 고윳값), 희소 행렬, 수치해석, 확률분포, 최적화, FFT, 특수 함수, SIMD · 병렬은 이후 버전 —
[docs/roadmap/ROADMAP.md](docs/roadmap/ROADMAP.md).

## 문서

[QUICKSTART](docs/QUICKSTART.md) · [API](docs/API.md) · [ARCHITECTURE](docs/ARCHITECTURE.md) · [수치 정책](docs/architecture/NUMERICS.md) ·
[알고리즘](docs/algorithms/) · [의존성 · 패키지](docs/DEPENDENCIES.md) · [벤치마크](docs/performance/BENCHMARK_RESULTS.md) ·
[로드맵 · 플랫폼 상태](docs/roadmap/ROADMAP.md) · [CHANGELOG](CHANGELOG.md) · [AGENTS.md](AGENTS.md) (기여 · AI 에이전트용)

## 플랫폼

| 플랫폼 | 상태 (v0.1.0) |
|---|---|
| Windows x64 / MSVC 19.44 | 빌드 · 시험 (Debug · Release · 결정론 · ASan · 공유) · 패키지 · 소비자 검증 완료 (로컬) |
| Linux x64 / GCC 14.2 | 빌드 · 시험 (Debug · Release · 결정론 · ASan+UBSan) · 패키지 · 소비자 검증 완료 (Ubuntu 24.04 Docker 컨테이너) |
| Linux x64 / Clang, macOS ARM64 / Apple Clang | 프리셋 · CI 작업 정의됨, **미검증** (실행 결과 없음) |

자세한 상태 표: [ROADMAP 플랫폼 상태](docs/roadmap/ROADMAP.md#플랫폼-상태).
