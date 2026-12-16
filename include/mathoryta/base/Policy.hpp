#pragma once
// 정밀도 정책 (Base 모듈). docs/architecture/NUMERICS.md "정밀도 정책".
//
// PrecisionPolicy 는 누적 (합 · 내적 · 평균 · 분산) 의 오차와 속도를 고른다.
//   Fast      순서대로 더한다. 오차 한계 O(n ε). 가장 빠르다.
//   Balanced  쌍별 (pairwise) 합 (128 개 블록 안은 순서 합). 오차 한계 O((128 + log₂ n)·ε), 비용은 Fast 와
//             거의 같다. 기본값.
//   Accurate  Neumaier 보상 합. 오차 한계 2ε|S| + O(n ε²)·Σ|부분합|. Fast 의 약 2~4 배 비용.
//             (float 로 수백만 개를 더하면 둘째 항이 커진다 — 긴 float 합은 double 로 누적하는 것이 낫다)
//
// 결정론: v0.1 의 모든 알고리즘은 순차 실행이며 정책마다 연산 순서가 고정되어 있다. 같은 이진 파일 · 같은 입력이면
// 비트 단위로 같은 결과를 낸다. 서로 다른 컴파일러 · CPU 사이의 비트 동일성은 FMA 축약 여부에 달렸다 —
// MATHORYTA_ENABLE_DETERMINISTIC (컴파일된 코드) 와 소비자의 -ffp-contract=off 가 필요하다 (NUMERICS.md).
//
// 정책을 받지 않는 알고리즘 (행렬 곱 · 소거 · 기하) 은 문서에 고정된 순서를 적는다.
// 실행 정책 (Sequential · Parallel · Vectorized …) 은 SIMD · Parallel 모듈 (v0.7 · v0.8) 과 함께 추가한다.

#include <mathoryta/base/Base.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

enum class PrecisionPolicy : u32 {
    Fast = 0,
    Balanced = 1,
    Accurate = 2,
};

} // namespace mathoryta
