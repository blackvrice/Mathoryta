#pragma once
// 실행 시 버전 · 빌드 정보 (Base 모듈). 헤더의 매크로 (base/Version.hpp) 는 컴파일한 헤더의 버전,
// mathoryta::version() 은 실제로 링크된 라이브러리의 버전이다 — 둘을 비교하면 헤더 · 바이너리 불일치를 찾는다.
//
// 스레드 안전: 정적 데이터를 읽기만 한다.

#include <string_view>

#include <mathoryta/base/Base.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

struct MathVersion {
    int major = 0;
    int minor = 0;
    int patch = 0;
    std::string_view string;            // "0.1.0"
    std::string_view gitCommit;         // 빌드한 커밋 (없으면 "unknown")
    std::string_view axiontelaVersion;  // 연결한 Axiontela 버전 (잠금 파일의 정확한 버전)
    bool deterministicBuild = false;    // MATHORYTA_ENABLE_DETERMINISTIC 로 빌드했는가

    friend constexpr bool operator==(const MathVersion& a, const MathVersion& b) noexcept {
        return a.major == b.major && a.minor == b.minor && a.patch == b.patch;
    }
};

[[nodiscard]] MathVersion version() noexcept;

// 헤더와 라이브러리의 MAJOR.MINOR 가 같은가 (0.x 의 ABI 호환 규칙)
[[nodiscard]] inline bool isAbiCompatible(const MathVersion& linked) noexcept {
    return linked.major == MATHORYTA_VERSION_MAJOR && linked.minor == MATHORYTA_VERSION_MINOR;
}

} // namespace mathoryta
