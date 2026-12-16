#pragma once
// Mathoryta 공통 기반 (Base 모듈): ABI 네임스페이스 · 숫자 개념 (concept) · 인덱스 형식.
//
// 모든 공개 선언은 `namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE { ... }` 안에 있다 (ABI 태그 —
// base/Version.hpp). 사용자는 `mathoryta::` 로 쓴다.
//
// 숫자 개념
//   Real<T>          부동소수점 (float · double · long double · 구현이 제공하는 확장 부동소수점)
//   StandardReal<T>  float · double · long double 만. 컴파일된 (바이너리로 배포되는) 알고리즘은 이 세 형식으로
//                    명시적 인스턴스화되어 있다 — 다른 형식은 컴파일 오류가 난다 (링크 오류가 아니라).
//   Integer<T>       bool 을 뺀 정수
//   Arithmetic<T>    Real 또는 Integer. 원소 단위 산술 (덧셈 · 곱셈 · 전치 …) 은 정수도 지원한다.
//                    나눗셈 · 노름 · 역행렬 등 실수 의미가 필요한 연산은 Real 로 제한한다.
//
// 스레드 안전: 이 헤더는 형식과 개념만 정의한다.

#include <concepts>
#include <cstddef>
#include <type_traits>

#include <axiontela/base/Types.hpp>
#include <mathoryta/base/Version.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

// Axiontela 의 고정 폭 별칭을 그대로 쓴다 (중복 정의하지 않는다)
using axiontela::f32;
using axiontela::f64;
using axiontela::i32;
using axiontela::i64;
using axiontela::u32;
using axiontela::u64;
using axiontela::usize;

template <class T>
concept Real = std::floating_point<T>;

template <class T>
concept StandardReal = std::same_as<T, float> || std::same_as<T, double> || std::same_as<T, long double>;

template <class T>
concept Integer = std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>;

template <class T>
concept Arithmetic = Real<T> || Integer<T>;

} // namespace mathoryta
