# 기하 계산 — 최근접점 · 거리 · 교차 · 넓이 · 다각형 · 술어

구현: `include/mathoryta/geometry/` (`Primitives.hpp` · `Queries.hpp` · `Measure.hpp` · `Coordinates.hpp`), 다각형: `src/geometry/Geometry.cpp`.

범위: 순수 수학 질의만. 충돌 월드 · 넓은 단계 (broad phase) · 충돌 이벤트 · 강체 · 반응은 Dynamoryta 의 책임이다.

| 항목 | 내용 |
|---|---|
| 목적 | 도형 사이의 최근접점 · 거리 · 교차 매개변수, 넓이 · 부피, 다각형 성질, 방향 판정 |
| 시간 복잡도 | 도형 질의 O(1) (차원 N 에 선형), 다각형 O(n) |
| 공간 복잡도 | O(1) — 할당 없음 (다각형은 `std::span` 으로 받는다) |
| 스레드 안전 | 순수 함수 · 값 타입 |

## 구현 방식

| 질의 | 방법 |
|---|---|
| 점-직선/반직선/선분 | 투영 매개변수 t = (p − o)·d / d·d, 반직선 t ≥ 0, 선분 [0, 1] 로 자름. d = 0 (퇴화) 이면 t = 0 |
| 점-삼각형 | Ericson 5.1.5 의 보로노이 영역 판정. 퇴화 (넓이 0) 삼각형은 세 변 중 가장 가까운 점으로 대체 |
| 선분-선분 | Ericson 5.1.9 (평행 · 퇴화 처리 포함) |
| 반직선-평면 | t = (offset − n·o)/(n·d), \|n·d\| ≤ ε·\|d\| 면 평행 → nullopt |
| 반직선-구 | 근의 공식 (시작점이 안이면 t = 0) |
| 반직선-AABB | 슬랩 방법 (1/d 의 ±Inf 를 IEEE 규칙으로 이용), [tEnter, tExit] |
| 반직선-삼각형 | Möller–Trumbore (양면), 행렬식 \|det\| ≤ ε·규모 이면 평행 |
| 평면-평면 | 교선 방향 n₁ × n₂, 원점에 가장 가까운 점 |
| 다각형 넓이 · 중심 | 첫 꼭짓점을 원점으로 옮긴 뒤 (좌표 크기에 의한 상쇄 감소) 신발끈 공식을 Neumaier 합으로 |
| 점-다각형 포함 | 교차 수 (짝홀) 규칙 — 경계 위 점의 결과는 정의하지 않는다 |
| 볼록성 | 모든 회전 부호가 같고 총 회전각 ≈ 2π (자기 교차 별 모양 배제) |
| 술어 | orient2d = (b−a)×(c−a), orient3d · inCircle 행렬식 — 부동소수점 직접 계산 |

## 수치 안정성 · 허용 오차

- 술어는 **적응 정밀이 아니다**: 거의 일직선 · 공원 (cocircular) 입력에서 부호가 틀릴 수 있다. `orientation()` 은 상대 허용치 안을 Collinear 로 돌려준다. Shewchuk 식 견고한 술어는 v0.10.
- 다각형 넓이: 원점 이동 + 보상 합. 원점에서 10⁶ 떨어진 다각형의 오차는 좌표 표현 오차 (ulp(10⁶) ≈ 1.2·10⁻¹⁰) 가 지배한다 — 시험 한계: 16nε·A + 둘레·δ.
- 평행 판정 허용치는 ε 에 비례하는 상대값 (문서화된 값만 사용).
- 좌표 변환은 `atan2` · `hypot` · `sin` · `cos` 를 쓴다 — 플랫폼 간 비트 동일을 보장하지 않는다.

## 제한 사항

- Convex hull · 삼각분할 · OBB · 원기둥 · 원뿔 · 견고한 술어 — v0.10 (ROADMAP).
- 자기 교차 다각형의 넓이는 부호 있는 합 (겹친 부분이 상쇄된다).
- 점-다각형 포함은 경계에서 정의되지 않는다.

## 검증

| 성질 | 시험 |
|---|---|
| 각 질의의 정확값 · 경계 (평행 · 뒤쪽 · 시작점 안 · 모서리 · 퇴화) | `tests/unit/test_geometry.cpp` |
| 정 n 각형 넓이 · 둘레 (원점 / 10⁶ 이동) | accuracy "Geometry: regular polygon" |
| 일직선 삼각형 · 다각형, 빈 다각형 | stress "Geometry degenerate inputs" |

## 참고

- C. Ericson, *Real-Time Collision Detection*, Morgan Kaufmann 2005, 5 장.
- T. Möller, B. Trumbore, "Fast, Minimum Storage Ray/Triangle Intersection", JGT 2(1), 1997.
- J. R. Shewchuk, "Adaptive Precision Floating-Point Arithmetic and Fast Robust Geometric Predicates", DCG 18, 1997 (향후).
