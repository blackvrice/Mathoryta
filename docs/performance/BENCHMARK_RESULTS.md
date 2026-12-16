# 벤치마크 결과

`benchmarks/bench_main.cpp` (std::chrono, 워밍업 1 회 후 반복 측정, min · median 보고). 처리량은 **min 시간** 기준.
기준선 "naive" 는 같은 실행 파일 안의 교과서식 i-j-k 삼중 루프다. **다른 라이브러리 (Eigen · BLAS · MKL …) 와는 비교하지 않았다** — 그런 비교 결과나 우위를 주장하지 않는다.

## 측정 환경 (2026-12-16)

| 항목 | 값 |
|---|---|
| CPU | Intel Core i7-14700K (20 코어 / 28 스레드, 하이브리드 P/E 코어 — 스레드 고정 없음) |
| 메모리 | 64 GB |
| OS | Windows 11 Pro 10.0.26300 |
| 컴파일러 | MSVC 19.44.35228 (VS 2022), `/O2 /Ob2 /DNDEBUG`, `/fp:precise` (기본), `/arch` 미지정 (SSE2) |
| 구성 | `windows-msvc` 프리셋 Release, 정적 라이브러리, 결정론 빌드 아님 (MSVC 는 결과가 같다 — NUMERICS.md 6 장) |
| 스레드 | 1 (v0.1 은 순차 실행) |
| 반복 | 15 회 (512³ gemm · 300×300 역행렬 5 회) — 1 회 실행 결과 |

## 결과

| 벤치마크 | min (µs) | median (µs) | 처리량 |
|---|---:|---:|---:|
| gemm 32³ (Mathoryta `multiplyInto`) | 7.6 | 7.7 | 8.62 GFLOP/s |
| gemm 32³ (naive i-j-k) | 12.6 | 12.6 | 5.20 GFLOP/s |
| gemm 128³ (Mathoryta) | 402.6 | 424.5 | 10.42 GFLOP/s |
| gemm 128³ (naive) | 1200.6 | 1242.9 | 3.49 GFLOP/s |
| gemm 256³ (Mathoryta) | 3180.6 | 3231.6 | 10.55 GFLOP/s |
| gemm 256³ (naive) | 12464.1 | 13046.2 | 2.69 GFLOP/s |
| gemm 512³ (Mathoryta) | 27405.8 | 27802.7 | 9.80 GFLOP/s |
| gemm 512³ (naive) | 122888.5 | 124711.4 | 2.18 GFLOP/s |
| gemv 1024×1024 | 713.2 | 735.6 | 2.94 GFLOP/s |
| dot 2²⁰ (Fast) | 800.0 | 1102.3 | 2.62 GFLOP/s |
| dot 2²⁰ (Balanced) | 1564.7 | 2973.2 | 1.34 GFLOP/s |
| dot 2²⁰ (Accurate) | 1026.8 | 2003.0 | 2.04 GFLOP/s |
| determinant 16×16 | 1.8 | 1.9 | 1.52 GFLOP/s (⅔n³) |
| inverse 16×16 | 6.4 | 6.5 | 1.28 GFLOP/s (2n³) |
| determinant 100×100 | 214.1 | 215.3 | 3.11 GFLOP/s |
| inverse 100×100 | 925.3 | 938.7 | 2.16 GFLOP/s |
| determinant 300×300 | 5208.0 | 5382.4 | 3.46 GFLOP/s |
| inverse 300×300 | 23713.2 | 24526.8 | 2.28 GFLOP/s |
| inverse `FixedMatrix<double,4,4>` ×1000 | 193.8 | 194.9 | 5.2 M inv/s |
| mean 2²⁰ (Fast / Balanced / Accurate) | 735.4 / 548.8 / 958.5 | 764.1 / 593.2 / 1073.1 | 1.43 / 1.91 / 1.09 G elem/s |
| variance 2²⁰ (Fast / Balanced / Accurate) | 2208.2 / 1874.0 / 3001.7 | 2332.7 / 2030.3 / 3194.1 | 0.48 / 0.56 / 0.35 G elem/s |
| RunningStatistics::add 2²⁰ | 4667.5 | 4772.9 | 0.22 G elem/s |
| median 2²⁰ (복사 + nth_element) | 13698.0 | 14902.1 | 77 M elem/s |
| solveCubic ×1024 | 108.6 | 111.1 | 9.4 M solve/s |
| Polynomial 63 차 평가 ×1000 | 68.8 | 68.8 | 1.83 GFLOP/s |
| polygonArea 2¹⁶ 꼭짓점 | 121.9 | 122.0 | 0.54 G vert/s |
| closestPoint(삼각형) ×10000 | 250.8 | 253.9 | 40 M query/s |

## 해석 (측정된 것만)

- 블록 i-k-j gemm 은 같은 바이너리의 naive i-j-k 대비 1.7× (32³) ~ 4.5× (512³) 빨랐다. 큰 크기에서도 약 10 GFLOP/s 를 유지한다 (naive 는 캐시 미스로 2.2 까지 떨어짐).
- Balanced (쌍별) 평균은 이 측정에서 Fast 보다 빨랐다 (548.8 vs 735.4 µs) — 블록 안 독립 누적이 의존 사슬을 끊기 때문으로 추정하지만 원인을 분석하지는 않았다. Accurate 평균은 Fast 의 1.3 배, 분산은 1.4 배.
- dot 의 median 이 min 보다 크게 흔들렸다 (Balanced 1.9 배) — 하이브리드 코어 스케줄링 · 주파수 변화로 보이며 스레드 고정 · 반복 실행으로 재측정이 필요하다. 이 행들의 정책 간 순위는 신뢰하지 않는다.
- 행렬식 · 역행렬은 2~3.5 GFLOP/s 로 gemm 보다 낮다 (비블록 LU — v0.2 에서 블록 LU 검토).
- 중앙값은 입력 복사 + NaN 검사 + `nth_element` 비용이다.

## 측정하지 않은 것

메모리 사용량 · 할당 횟수 (뷰 커널은 할당이 없도록 설계 — 계측은 하지 않음), 캐시 효율, 바이너리 크기, 컴파일 시간, SIMD 가속 (v0.7), 멀티스레드 확장성 (v0.8), 다른 컴파일러 · 플랫폼, 외부 라이브러리 비교.

## 재현

```
build.cmd --build --preset windows-msvc-release
build\windows-msvc\benchmarks\Release\mathoryta_bench.exe          (빠른 확인: --quick)
```
