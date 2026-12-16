#include <mathoryta/base/MathError.hpp>

#include <cstdio>
#include <cstdlib>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

std::string_view errorCodeName(MathErrorCode code) noexcept {
    switch (code) {
    case MathErrorCode::InvalidArgument: return "InvalidArgument";
    case MathErrorCode::DimensionMismatch: return "DimensionMismatch";
    case MathErrorCode::EmptyInput: return "EmptyInput";
    case MathErrorCode::InsufficientData: return "InsufficientData";
    case MathErrorCode::DomainError: return "DomainError";
    case MathErrorCode::DivisionByZero: return "DivisionByZero";
    case MathErrorCode::SingularMatrix: return "SingularMatrix";
    case MathErrorCode::NotConverged: return "NotConverged";
    case MathErrorCode::Overflow: return "Overflow";
    case MathErrorCode::NonFiniteInput: return "NonFiniteInput";
    case MathErrorCode::AliasingViolation: return "AliasingViolation";
    case MathErrorCode::Unsupported: return "Unsupported";
    case MathErrorCode::OutOfRange: return "OutOfRange";
    }
    return "Unknown";
}

std::string describe(const MathError& error) {
    std::string text(errorCodeName(error.code));
    if (error.detail != nullptr && error.detail[0] != '\0') {
        text += ": ";
        text += error.detail;
    }
    return text;
}

axiontela::Error toAxiontelaError(const MathError& error) {
    axiontela::ErrorCode code = axiontela::ErrorCode::InvalidArgument;
    switch (error.code) {
    case MathErrorCode::Unsupported: code = axiontela::ErrorCode::Unsupported; break;
    case MathErrorCode::OutOfRange:
    case MathErrorCode::Overflow: code = axiontela::ErrorCode::OutOfRange; break;
    default: break;
    }
    return axiontela::Error{code, describe(error), "mathoryta", 0};
}

namespace detail {
void contractViolation(const char* condition, const char* message, const char* file, int line) noexcept {
    std::fprintf(stderr, "Mathoryta precondition failed: %s (%s) at %s:%d\n", message, condition, file, line);
    std::fflush(stderr);
    std::abort();
}
} // namespace detail

} // namespace mathoryta
