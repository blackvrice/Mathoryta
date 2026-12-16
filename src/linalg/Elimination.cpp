// 가우스 소거 커널의 컴파일된 인스턴스 (float · double · long double). linalg/Elimination.hpp 참고.
#include <mathoryta/linalg/Elimination.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

#define MATHORYTA_LINALG_INSTANTIATE_ELIMINATION(T)                                                              \
    template detail::LuStatus detail::luInPlace<T>(MatrixView<T>, std::span<std::size_t>, T) noexcept;           \
    template void detail::luSolveInPlace<T>(MatrixView<const T>, std::span<const std::size_t>, MatrixView<T>) noexcept; \
    template std::size_t detail::rankInPlace<T>(MatrixView<T>, T) noexcept;
MATHORYTA_LINALG_INSTANTIATE_ELIMINATION(float)
MATHORYTA_LINALG_INSTANTIATE_ELIMINATION(double)
MATHORYTA_LINALG_INSTANTIATE_ELIMINATION(long double)
#undef MATHORYTA_LINALG_INSTANTIATE_ELIMINATION

} // namespace mathoryta
