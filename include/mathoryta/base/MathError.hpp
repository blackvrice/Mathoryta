#pragma once
// 수학 연산의 오류 표현 (Base 모듈). docs/API.md "Base", docs/architecture/NUMERICS.md "오류 정책".
//
// 세 가지 실패를 구분한다.
//   1. 입력 · 수치 실패 (빈 데이터 · 특이 행렬 · 정의역 밖 · 비수렴 …) → MathResult<T> 로 돌려준다.
//   2. 프로그래머 오류 (고정 크기 형식은 컴파일 시간에, 동적 형식의 연산자에서 차원 불일치 · 범위 밖 인덱스) →
//      MATHORYTA_EXPECTS 가 메시지를 남기고 std::abort (Release 에서도 켜져 있다 — 비용은 O(1) 비교).
//      검사 후 MathResult 를 돌려받으려면 연산자 대신 이름 있는 함수 (add · multiply · solve …) 를 쓴다.
//   3. IEEE 754 특수값 (NaN · ±Inf) → 기본은 전파한다. 정렬이 필요한 연산 (median · quantile …) 처럼
//      전파가 정의되지 않는 곳만 MathErrorCode::NonFiniteInput 을 돌려준다.
//
// 왜 axiontela::Error 를 직접 쓰지 않는가: axiontela::Error 는 std::string 두 개를 가진다 (할당). 수학 연산은
// 뜨거운 경로에서 실패를 자주 확인하므로 MathError 는 할당 없는 값 (코드 + 정적 문자열) 이다.
// SDK 경계에서는 toAxiontelaError · toAxiontelaResult 로 axiontela::Result 로 옮긴다 (ErrorCode 는 재사용).
//
// 스레드 안전: 값 타입. errorCodeName 은 정적 문자열을 돌려준다.
//
//   mathoryta::MathResult<double> r = mathoryta::mean(values);
//   if (!r) { std::println("{}", mathoryta::describe(r.error())); }

#include <expected>
#include <string>
#include <string_view>
#include <utility>

#include <axiontela/base/Error.hpp>
#include <mathoryta/base/Base.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

// ★ 값은 바꾸거나 재사용하지 않는다 — 끝에 추가만 한다 (직렬화 · 바인딩이 숫자로 쓸 수 있다).
enum class MathErrorCode : u32 {
    InvalidArgument = 1,  // 매개변수가 정의되지 않은 조합 (음수 크기 · 0 개 구간 · 잘못된 옵션)
    DimensionMismatch,    // 벡터 · 행렬 · 데이터 길이가 맞지 않는다
    EmptyInput,           // 원소가 없다
    InsufficientData,     // 표본이 부족하다 (예: 표본 분산에 n < 2)
    DomainError,          // 수학적 정의역 밖 (음수의 기하평균 · p ∉ [0,1] · 무한히 많은 해)
    DivisionByZero,       // 0 으로 나눔 (영벡터 정규화 · 0 다항식으로 나눔)
    SingularMatrix,       // 특이 (또는 허용 오차 안에서 특이) 행렬
    NotConverged,         // 반복 알고리즘이 최대 반복 안에 수렴하지 않았다
    Overflow,             // 결과가 형식의 범위를 넘는다
    NonFiniteInput,       // NaN · Inf 가 정의되지 않는 연산에 들어왔다
    AliasingViolation,    // 출력 뷰가 입력 뷰와 겹친다 (그 연산은 제자리 계산을 지원하지 않는다)
    Unsupported,          // 이 버전에서 지원하지 않는 경우 (예: 4 차 이상 다항식의 근 — v0.2)
    OutOfRange,           // 인덱스 · 매개변수가 허용 범위 밖
};
inline constexpr MathErrorCode kLastMathErrorCode = MathErrorCode::OutOfRange;

struct MathError {
    MathErrorCode code = MathErrorCode::InvalidArgument;
    // 원인 설명. ★ 정적 수명 문자열 (문자열 리터럴) 만 넣는다 — MathError 는 소유하지 않는다.
    const char* detail = "";

    friend constexpr bool operator==(const MathError& a, const MathError& b) noexcept { return a.code == b.code; }
};

template <class T>
using MathResult = std::expected<T, MathError>;

[[nodiscard]] constexpr std::unexpected<MathError> makeMathError(MathErrorCode code, const char* detail = "") noexcept {
    return std::unexpected<MathError>(MathError{code, detail});
}

// "SingularMatrix" 같은 이름. 알 수 없는 값은 "Unknown".
[[nodiscard]] std::string_view errorCodeName(MathErrorCode code) noexcept;

// "SingularMatrix: pivot below tolerance"
[[nodiscard]] std::string describe(const MathError& error);

// Axiontela 오류로 옮긴다 (SDK 경계 · 로그). 대응: Unsupported → Unsupported, OutOfRange · Overflow → OutOfRange,
// 그 밖 → InvalidArgument (입력 · 수치 문제). message 는 describe(error), context 는 "mathoryta".
[[nodiscard]] axiontela::Error toAxiontelaError(const MathError& error);

template <class T>
[[nodiscard]] axiontela::Result<T> toAxiontelaResult(MathResult<T> result) {
    if (result) {
        if constexpr (std::is_void_v<T>) {
            return {};
        } else {
            return std::move(*result);
        }
    }
    return std::unexpected<axiontela::Error>(toAxiontelaError(result.error()));
}

namespace detail {
[[noreturn]] void contractViolation(const char* condition, const char* message, const char* file, int line) noexcept;
} // namespace detail

} // namespace mathoryta

// 전제 조건 (항상 켜져 있다). 실패하면 stderr 에 메시지를 쓰고 std::abort.
#define MATHORYTA_EXPECTS(condition, message)                                                                    \
    ((condition) ? static_cast<void>(0)                                                                         \
                 : ::mathoryta::detail::contractViolation(#condition, message, __FILE__, __LINE__))
