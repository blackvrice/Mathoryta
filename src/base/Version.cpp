#include <mathoryta/base/MathVersion.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

MathVersion version() noexcept {
    return MathVersion{MATHORYTA_VERSION_MAJOR,
                       MATHORYTA_VERSION_MINOR,
                       MATHORYTA_VERSION_PATCH,
                       MATHORYTA_VERSION_STRING,
                       MATHORYTA_GIT_COMMIT,
                       MATHORYTA_AXIONTELA_VERSION_STRING,
                       MATHORYTA_DETERMINISTIC_BUILD != 0};
}

} // namespace mathoryta
