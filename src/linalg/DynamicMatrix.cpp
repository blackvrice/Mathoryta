// 행렬 곱 커널의 컴파일된 인스턴스 (float · double · long double).
// 헤더 (linalg/Operations.hpp) 가 extern template 으로 선언하므로 소비자는 이 바이너리의 코드를 쓴다 —
// 소비자의 컴파일 옵션과 상관없이 같은 기계어 (결정론 · 컴파일 시간).
#include <mathoryta/linalg/Operations.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template MathResult<void> detail::gemm<float>(MatrixView<const float>, MatrixView<const float>, MatrixView<float>, float, float);
template MathResult<void> detail::gemm<double>(MatrixView<const double>, MatrixView<const double>, MatrixView<double>, double,
                                               double);
template MathResult<void> detail::gemm<long double>(MatrixView<const long double>, MatrixView<const long double>,
                                                    MatrixView<long double>, long double, long double);

} // namespace mathoryta
