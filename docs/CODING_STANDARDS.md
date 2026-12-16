# 코딩 규칙

## 1. 언어 · 형식

- C++23. 컴파일러 확장에 의존하지 않는다 (`/permissive-`, `-Wpedantic`). 소스는 UTF-8 (MSVC `/utf-8`).
- 경고: MSVC `/W4`, GCC/Clang `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wdouble-promotion …` — 프리셋은 경고를 오류로.
- 이름: 형식 `PascalCase`, 함수 · 변수 `camelCase`, 상수 `kPascalCase`, 멤버 `m_name`, 매크로 `MATHORYTA_UPPER`.
- 파일: 공개 `include/mathoryta/<dir>/Name.hpp`, 구현 `src/<dir>/Name.cpp`, 모듈 내부 공유 헤더 `src/<dir>/*Detail.hpp`.
- 모든 공개 선언은 `namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {` 안. 내부 도우미는 `detail` 하위 네임스페이스.
- 헤더 상단 주석: 무엇을 제공하는지 · 알고리즘 · 복잡도 · 오류 · NaN 정책 · 스레드 안전 · 짧은 사용 예 · 관련 문서. 헤더는 단독으로 컴파일되어야 한다 (`mathoryta_header_check` 가 확인).

## 2. API 규칙

- 실패할 수 있는 연산은 `MathResult<T>` (`[[nodiscard]]`). 예외를 던지지 않는다. 출력 매개변수 대신 반환값.
- 프로그래머 오류 (동적 연산자의 차원 불일치, 범위 밖 인덱스) 는 `MATHORYTA_EXPECTS` (항상 켜짐, 중단). 같은 검사를 값으로 받는 이름 있는 함수를 함께 제공한다.
- 뷰 커널은 `…Into(입력 뷰들, 출력 뷰)` 형식, 할당하지 않는다, 차원 · 별칭을 검사해 `MathResult<void>`.
- 정수 · 실수 의미가 다른 연산은 `Real` / `StandardReal` 로 제한한다 (조용히 정수 나눗셈을 하지 않는다).
- 표준 라이브러리 · Axiontela 에 있는 것은 다시 만들지 않는다 (`std::gcd` · `std::lcm` · `std::complex` · `std::lerp` · `std::clamp` · Axiontela Vec/Mat4/Quat · Random · Memory · Task).
- 매개변수로 받은 허용 오차 · 정책은 기본값을 가진다 (`PrecisionPolicy::Balanced`, `std::nullopt` 허용치).
- 미래 기능을 위한 추상화 · 빈 구현 · 빈 모듈을 미리 만들지 않는다.

## 3. 수치 코드 규칙

- 0 · 동등 비교는 의도가 문서화된 곳에서만 (정확한 0 피벗, 정확한 계수 0 잘라내기). 그 밖의 비교는 `Tolerance` 또는 이론적 한계.
- 상쇄가 생기는 식을 쓰지 않는다: 2 차 방정식 공식, 1-패스 분산, 정규 방정식 회귀 대신 안정적인 형태 (algorithms/ 문서).
- 넘침 가능한 중간값 (b², Σa²) 은 크기 조정 · `hypot` · `fma` 로.
- 누적 순서를 문서에 고정한다 (결정론 계약). 최적화가 순서를 바꾸면 결과 해시가 바뀐다 → CHANGELOG 에 기록하고 회귀 해시를 갱신한다.
- 새 알고리즘은 `docs/algorithms/` 에 목적 · 정의 · 구현 · 시간/공간 복잡도 · 안정성 · 허용 오차 · 제한 · 스레드 안전 · 참고 · 검증을 적는다.

## 4. 시험 규칙

- 단위 시험 실행 파일은 그 모듈 타깃 하나만 링크한다 (모듈 독립성 확인).
- 정확도 시험의 허용 오차는 이론 한계에서 유도해 식을 주석으로 남긴다. **실패 시 허용 오차를 넓히거나 시험을 지우지 않는다** — 구현 · 기준값 · 한계 유도를 확인하고, 기준값이 틀렸다면 독립적으로 (정확한 유리수 · 정수 계산 등) 다시 구해 근거를 적는다.
- 기준값을 외부 라이브러리 출력으로 기억에서 옮겨 적지 않는다 (2026-12-16 왜도 · 첨도 기준값 오류 — DEVELOPMENT_LOG).
- 무작위 시험은 Axiontela `CounterRng` 의 고정 시드 (`tests/support/TestRandom.hpp`) — 플랫폼 무관하게 같은 입력.
- 회귀 해시는 결정론 빌드에서만 비교하며, 초월 함수 결과는 해시에 넣지 않는다.

## 5. 빌드 · 의존 규칙

- 모듈 의존은 `cmake/MathorytaModuleGraph.cmake` 에만 선언한다. `tools/check_module_deps.cmake` (`ctest -L deps`) 가 include 를 대조한다.
- 공개 헤더에 OS · intrinsic 헤더 금지. 상위 SDK (Compute · Scientific · ML · Dynamoryta …) 참조 금지.
- 컴파일된 템플릿은 `src/` 에서 float · double · long double 로 명시적 인스턴스화하고 헤더에 `extern template` 를 둔다.
- 구현하지 않은 기능의 CMake 옵션 · 타깃을 추가하지 않는다.
