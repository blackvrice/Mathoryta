# Third-party notices

Mathoryta 라이브러리 (배포 패키지의 `lib/` · `include/`) 에는 서드파티 코드가 들어 있지 않다.
런타임 의존성 Axiontela (MIT) 는 패키지에 포함하지 않으며 잠금 파일로 별도 배포본을 가리킨다.

빌드 · 시험에만 쓰는 코드 (배포 패키지에 포함되지 않음):

| 구성 요소 | 위치 | 라이선스 | 용도 |
|---|---|---|---|
| doctest 2.5.0 | `tests/third_party/doctest/` | MIT (`tests/third_party/doctest/LICENSE.txt`) | 단위 · 정확도 · 회귀 · 스트레스 시험 |

`cmake/AxiontelaDependency.cmake` 와 `build.cmd` 는 같은 SDK 계열의 Sonoryta 저장소에서 가져왔다.
