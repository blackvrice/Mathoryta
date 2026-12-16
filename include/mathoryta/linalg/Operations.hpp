#pragma once
// 벡터 · 행렬 연산 커널 (LinearAlgebra 모듈). docs/API.md "LinearAlgebra · 연산", docs/algorithms/MATRIX_MULTIPLY.md.
//
// 두 층이 있다.
//   1. 뷰 커널 (…Into): 출력 뷰에 쓴다 — 할당 없음 · 임의 보폭 · 외부 버퍼. 차원 · 별칭 검사 후 MathResult<void>.
//      원소 단위 연산 (addInto · subtractInto · hadamardInto · scaleInto · axpy) 은 출력이 입력과 *정확히 같은* 뷰면
//      제자리 계산을 허용한다. 부분적으로 겹치면 AliasingViolation.
//      multiplyInto · transposeInto 는 출력이 입력과 겹치면 AliasingViolation (임시 버퍼를 몰래 만들지 않는다).
//   2. 소유 형식 편의 함수: add · subtract · multiply · transpose … → MathResult<DynamicMatrix/DynamicVector>,
//      그리고 DynamicMatrix 의 * 연산자 (차원 불일치는 중단).
//
// 누적 순서 (결정론): 내적 · 행렬 곱의 각 원소는 k = 0..K-1 순서로 더한다 (블록 커널도 같은 순서).
// 따라서 연속 · 보폭 경로, 블록 크기와 상관없이 같은 입력은 비트 단위로 같은 결과를 낸다 (같은 이진 파일 기준).
// 행렬 곱 비용: O(M·N·K) 시간, 추가 공간 O(1) (alpha ≠ 1 또는 beta ≠ 0 이면 O(M·N) 임시).
//
// 스레드 안전: 순수 함수. 서로 다른 출력에 동시에 써도 된다.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/base/Summation.hpp>
#include <mathoryta/linalg/DynamicMatrix.hpp>
#include <mathoryta/linalg/DynamicVector.hpp>
#include <mathoryta/linalg/FixedMatrix.hpp>
#include <mathoryta/linalg/FixedVector.hpp>
#include <mathoryta/linalg/MatrixView.hpp>
#include <mathoryta/linalg/VectorView.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <class A, class B>
concept SameElement = std::same_as<std::remove_const_t<A>, std::remove_const_t<B>>;

enum class MatrixNorm : u32 {
    One = 0,       // 최대 열 절댓값 합
    Infinity = 1,  // 최대 행 절댓값 합
    Frobenius = 2, // sqrt(Σ a²) — 넘침 안전 (크기 조정 제곱합)
    MaxAbs = 3,    // max |a|
};

namespace detail {

// 출력이 입력과 같은 뷰이거나 (제자리) 겹치지 않는가
template <class A, class B>
[[nodiscard]] bool sameOrDisjoint(const VectorView<A>& in, const VectorView<B>& out) noexcept {
    if (in.data() == out.data() && in.stride() == out.stride() && in.size() == out.size()) {
        return true;
    }
    return !mayAlias(in, out);
}
template <class A, class B>
[[nodiscard]] bool sameOrDisjoint(const MatrixView<A>& in, const MatrixView<B>& out) noexcept {
    if (in.data() == out.data() && in.rowStride() == out.rowStride() && in.colStride() == out.colStride() &&
        in.rows() == out.rows() && in.cols() == out.cols()) {
        return true;
    }
    return !mayAlias(in, out);
}

// C = alpha · A · B + beta · C  (beta == 0 이면 C 를 읽지 않는다 — BLAS 규칙)
template <Arithmetic T>
MathResult<void> gemm(MatrixView<const T> a, MatrixView<const T> b, MatrixView<T> c, T alpha, T beta) {
    const std::size_t m = a.rows();
    const std::size_t k = a.cols();
    const std::size_t n = b.cols();
    if (b.rows() != k || c.rows() != m || c.cols() != n) {
        return makeMathError(MathErrorCode::DimensionMismatch, "multiply: inner or output dimensions differ");
    }
    if (mayAlias(a, MatrixView<const T>(c)) || mayAlias(b, MatrixView<const T>(c))) {
        return makeMathError(MathErrorCode::AliasingViolation, "multiply: output overlaps an input");
    }
    if (m == 0 || n == 0) {
        return {};
    }
    const bool direct = alpha == T(1) && beta == T(0);

    if (a.isContiguousRowMajor() && b.isContiguousRowMajor() && c.isContiguousRowMajor()) {
        // 블록 i-k-j 커널: B 의 kb x nb 블록을 캐시에 두고 A 의 모든 행이 재사용한다.
        constexpr std::size_t kBlockK = 128;
        constexpr std::size_t kBlockN = 256;
        std::vector<T> temp;
        T* out = c.data();
        if (!direct) {
            temp.assign(m * n, T(0));
            out = temp.data();
        } else {
            std::fill(c.data(), c.data() + m * n, T(0));
        }
        const T* pa = a.data();
        const T* pb = b.data();
        for (std::size_t j0 = 0; j0 < n; j0 += kBlockN) {
            const std::size_t j1 = std::min(n, j0 + kBlockN);
            for (std::size_t k0 = 0; k0 < k; k0 += kBlockK) {
                const std::size_t k1 = std::min(k, k0 + kBlockK);
                for (std::size_t i = 0; i < m; ++i) {
                    T* crow = out + i * n;
                    const T* arow = pa + i * k;
                    for (std::size_t kk = k0; kk < k1; ++kk) {
                        const T aik = arow[kk];
                        const T* brow = pb + kk * n;
                        for (std::size_t j = j0; j < j1; ++j) {
                            crow[j] += aik * brow[j];
                        }
                    }
                }
            }
        }
        if (!direct) {
            for (std::size_t i = 0; i < m; ++i) {
                for (std::size_t j = 0; j < n; ++j) {
                    const T s = alpha * temp[i * n + j];
                    c(i, j) = beta == T(0) ? s : static_cast<T>(s + beta * c(i, j));
                }
            }
        }
        return {};
    }

    // 일반 보폭 경로 — 같은 누적 순서 (k 증가)
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            T s = T(0);
            for (std::size_t kk = 0; kk < k; ++kk) {
                s += a(i, kk) * b(kk, j);
            }
            if (direct) {
                c(i, j) = s;
            } else {
                const T scaled = alpha * s;
                c(i, j) = beta == T(0) ? scaled : static_cast<T>(scaled + beta * c(i, j));
            }
        }
    }
    return {};
}

// y = A · x
template <Arithmetic T>
MathResult<void> gemv(MatrixView<const T> a, VectorView<const T> x, VectorView<T> y) {
    if (a.cols() != x.size() || a.rows() != y.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "multiply: matrix-vector dimensions differ");
    }
    if (mayAlias(x, VectorView<const T>(y)) || mayAlias(MatrixView<const T>(a), MatrixView<const T>(y.data(), y.size(), 1, y.stride(), 1))) {
        return makeMathError(MathErrorCode::AliasingViolation, "multiply: output overlaps an input");
    }
    for (std::size_t i = 0; i < a.rows(); ++i) {
        T s = T(0);
        for (std::size_t k = 0; k < a.cols(); ++k) {
            s += a(i, k) * x[k];
        }
        y[i] = s;
    }
    return {};
}

// LAPACK lassq 방식의 넘침 안전 제곱합: scale² · ssq
template <Real T>
struct ScaledSumSquares {
    T scale = T(0);
    T ssq = T(1);
    bool nan = false;
    void add(T value) noexcept {
        if (std::isnan(value)) {
            nan = true;
            return;
        }
        if (value == T(0)) {
            return;
        }
        const T a = std::abs(value);
        if (std::isinf(a)) {
            scale = a;
            ssq = T(1);
            return;
        }
        if (std::isinf(scale)) {
            return;
        }
        if (scale < a) {
            const T r = scale / a;
            ssq = T(1) + ssq * r * r;
            scale = a;
        } else {
            const T r = a / scale;
            ssq += r * r;
        }
    }
    [[nodiscard]] T norm() const noexcept {
        if (nan) {
            return std::numeric_limits<T>::quiet_NaN();
        }
        return scale == T(0) ? T(0) : scale * std::sqrt(ssq);
    }
};

} // namespace detail

// 컴파일된 인스턴스 (src/linalg/DynamicMatrix.cpp) — float · double · long double 은 바이너리에서 가져온다
extern template MathResult<void> detail::gemm<float>(MatrixView<const float>, MatrixView<const float>, MatrixView<float>, float, float);
extern template MathResult<void> detail::gemm<double>(MatrixView<const double>, MatrixView<const double>, MatrixView<double>, double, double);
extern template MathResult<void> detail::gemm<long double>(MatrixView<const long double>, MatrixView<const long double>,
                                                           MatrixView<long double>, long double, long double);

// =====================================================================================================
// 벡터 뷰 커널
// =====================================================================================================

template <class TA, class TB, Arithmetic T>
    requires SameElement<TA, T> && SameElement<TB, T>
MathResult<void> addInto(VectorView<TA> a, VectorView<TB> b, VectorView<T> out) noexcept {
    if (a.size() != b.size() || a.size() != out.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "add: vector sizes differ");
    }
    if (!detail::sameOrDisjoint(a, out) || !detail::sameOrDisjoint(b, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "add: output partially overlaps an input");
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = a[i] + b[i];
    }
    return {};
}

template <class TA, class TB, Arithmetic T>
    requires SameElement<TA, T> && SameElement<TB, T>
MathResult<void> subtractInto(VectorView<TA> a, VectorView<TB> b, VectorView<T> out) noexcept {
    if (a.size() != b.size() || a.size() != out.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "subtract: vector sizes differ");
    }
    if (!detail::sameOrDisjoint(a, out) || !detail::sameOrDisjoint(b, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "subtract: output partially overlaps an input");
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = a[i] - b[i];
    }
    return {};
}

template <class TA, class TB, Arithmetic T>
    requires SameElement<TA, T> && SameElement<TB, T>
MathResult<void> hadamardInto(VectorView<TA> a, VectorView<TB> b, VectorView<T> out) noexcept {
    if (a.size() != b.size() || a.size() != out.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "hadamard: vector sizes differ");
    }
    if (!detail::sameOrDisjoint(a, out) || !detail::sameOrDisjoint(b, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "hadamard: output partially overlaps an input");
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = a[i] * b[i];
    }
    return {};
}

template <class TA, Arithmetic T>
    requires SameElement<TA, T>
MathResult<void> scaleInto(VectorView<TA> a, std::type_identity_t<T> s, VectorView<T> out) noexcept {
    if (a.size() != out.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "scale: vector sizes differ");
    }
    if (!detail::sameOrDisjoint(a, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "scale: output partially overlaps the input");
    }
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = a[i] * s;
    }
    return {};
}

// y += alpha · x
template <class TX, Arithmetic T>
    requires SameElement<TX, T>
MathResult<void> axpy(std::type_identity_t<T> alpha, VectorView<TX> x, VectorView<T> y) noexcept {
    if (x.size() != y.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "axpy: vector sizes differ");
    }
    if (!detail::sameOrDisjoint(x, y)) {
        return makeMathError(MathErrorCode::AliasingViolation, "axpy: y partially overlaps x");
    }
    for (std::size_t i = 0; i < y.size(); ++i) {
        y[i] += alpha * x[i];
    }
    return {};
}

template <class TA, class TB>
    requires SameElement<TA, TB> && Arithmetic<std::remove_const_t<TA>>
[[nodiscard]] MathResult<std::remove_const_t<TA>> dot(VectorView<TA> a, VectorView<TB> b,
                                                      PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    using T = std::remove_const_t<TA>;
    if (a.size() != b.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "dot: vector sizes differ");
    }
    return dotIndexed<T>(a.size(), [&](std::size_t i) { return a[i]; }, [&](std::size_t i) { return b[i]; }, policy);
}

// 넘침 안전 L2 노름
template <class TA>
    requires Real<std::remove_const_t<TA>>
[[nodiscard]] std::remove_const_t<TA> norm2(VectorView<TA> v) noexcept {
    detail::ScaledSumSquares<std::remove_const_t<TA>> acc;
    for (std::size_t i = 0; i < v.size(); ++i) {
        acc.add(v[i]);
    }
    return acc.norm();
}

template <class TA>
    requires Real<std::remove_const_t<TA>>
[[nodiscard]] std::remove_const_t<TA> norm1(VectorView<TA> v, PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    using T = std::remove_const_t<TA>;
    return sumIndexed<T>(v.size(), [&](std::size_t i) { return std::abs(v[i]); }, policy);
}

template <class TA>
    requires Real<std::remove_const_t<TA>>
[[nodiscard]] std::remove_const_t<TA> normInf(VectorView<TA> v) noexcept {
    using T = std::remove_const_t<TA>;
    T m = T(0);
    for (std::size_t i = 0; i < v.size(); ++i) {
        const T a = std::abs(v[i]);
        if (!(a <= m)) {
            m = a;
        }
    }
    return m;
}

// =====================================================================================================
// 행렬 뷰 커널
// =====================================================================================================

template <class TA, class TB, Arithmetic T>
    requires SameElement<TA, T> && SameElement<TB, T>
MathResult<void> addInto(MatrixView<TA> a, MatrixView<TB> b, MatrixView<T> out) noexcept {
    if (a.rows() != b.rows() || a.cols() != b.cols() || a.rows() != out.rows() || a.cols() != out.cols()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "add: matrix dimensions differ");
    }
    if (!detail::sameOrDisjoint(a, out) || !detail::sameOrDisjoint(b, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "add: output partially overlaps an input");
    }
    for (std::size_t i = 0; i < out.rows(); ++i) {
        for (std::size_t j = 0; j < out.cols(); ++j) {
            out(i, j) = a(i, j) + b(i, j);
        }
    }
    return {};
}

template <class TA, class TB, Arithmetic T>
    requires SameElement<TA, T> && SameElement<TB, T>
MathResult<void> subtractInto(MatrixView<TA> a, MatrixView<TB> b, MatrixView<T> out) noexcept {
    if (a.rows() != b.rows() || a.cols() != b.cols() || a.rows() != out.rows() || a.cols() != out.cols()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "subtract: matrix dimensions differ");
    }
    if (!detail::sameOrDisjoint(a, out) || !detail::sameOrDisjoint(b, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "subtract: output partially overlaps an input");
    }
    for (std::size_t i = 0; i < out.rows(); ++i) {
        for (std::size_t j = 0; j < out.cols(); ++j) {
            out(i, j) = a(i, j) - b(i, j);
        }
    }
    return {};
}

template <class TA, class TB, Arithmetic T>
    requires SameElement<TA, T> && SameElement<TB, T>
MathResult<void> hadamardInto(MatrixView<TA> a, MatrixView<TB> b, MatrixView<T> out) noexcept {
    if (a.rows() != b.rows() || a.cols() != b.cols() || a.rows() != out.rows() || a.cols() != out.cols()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "hadamard: matrix dimensions differ");
    }
    if (!detail::sameOrDisjoint(a, out) || !detail::sameOrDisjoint(b, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "hadamard: output partially overlaps an input");
    }
    for (std::size_t i = 0; i < out.rows(); ++i) {
        for (std::size_t j = 0; j < out.cols(); ++j) {
            out(i, j) = a(i, j) * b(i, j);
        }
    }
    return {};
}

template <class TA, Arithmetic T>
    requires SameElement<TA, T>
MathResult<void> scaleInto(MatrixView<TA> a, std::type_identity_t<T> s, MatrixView<T> out) noexcept {
    if (a.rows() != out.rows() || a.cols() != out.cols()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "scale: matrix dimensions differ");
    }
    if (!detail::sameOrDisjoint(a, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "scale: output partially overlaps the input");
    }
    for (std::size_t i = 0; i < out.rows(); ++i) {
        for (std::size_t j = 0; j < out.cols(); ++j) {
            out(i, j) = a(i, j) * s;
        }
    }
    return {};
}

// out = aᵀ (out 은 a 와 겹치면 안 된다 — 정사각 제자리 전치는 transposeInPlace)
template <class TA, Arithmetic T>
    requires SameElement<TA, T>
MathResult<void> transposeInto(MatrixView<TA> a, MatrixView<T> out) noexcept {
    if (a.rows() != out.cols() || a.cols() != out.rows()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "transpose: output must be cols x rows");
    }
    if (mayAlias(a, out)) {
        return makeMathError(MathErrorCode::AliasingViolation, "transpose: output overlaps the input");
    }
    for (std::size_t i = 0; i < a.rows(); ++i) {
        for (std::size_t j = 0; j < a.cols(); ++j) {
            out(j, i) = a(i, j);
        }
    }
    return {};
}

template <Arithmetic T>
MathResult<void> transposeInPlace(MatrixView<T> a) noexcept {
    if (!a.isSquare()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "transposeInPlace: matrix must be square");
    }
    for (std::size_t i = 0; i < a.rows(); ++i) {
        for (std::size_t j = i + 1; j < a.cols(); ++j) {
            std::swap(a(i, j), a(j, i));
        }
    }
    return {};
}

// C = alpha · A · B + beta · C. C 는 A · B 와 겹치면 안 된다. beta == 0 이면 C 의 이전 값을 읽지 않는다.
template <class TA, class TB, Arithmetic T>
    requires SameElement<TA, T> && SameElement<TB, T>
MathResult<void> multiplyInto(MatrixView<TA> a, MatrixView<TB> b, MatrixView<T> c, std::type_identity_t<T> alpha = T(1),
                              std::type_identity_t<T> beta = T(0)) {
    return detail::gemm<T>(MatrixView<const T>(a), MatrixView<const T>(b), c, alpha, beta);
}

// y = A · x
template <class TA, class TX, Arithmetic T>
    requires SameElement<TA, T> && SameElement<TX, T>
MathResult<void> multiplyInto(MatrixView<TA> a, VectorView<TX> x, VectorView<T> y) {
    return detail::gemv<T>(MatrixView<const T>(a), VectorView<const T>(x), y);
}

template <class TA>
    requires Arithmetic<std::remove_const_t<TA>>
[[nodiscard]] MathResult<std::remove_const_t<TA>> trace(MatrixView<TA> a) noexcept {
    using T = std::remove_const_t<TA>;
    if (!a.isSquare()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "trace: matrix must be square");
    }
    T s = T(0);
    for (std::size_t i = 0; i < a.rows(); ++i) {
        s += a(i, i);
    }
    return s;
}

template <class TA>
    requires Real<std::remove_const_t<TA>>
[[nodiscard]] std::remove_const_t<TA> norm(MatrixView<TA> a, MatrixNorm kind = MatrixNorm::Frobenius) noexcept {
    using T = std::remove_const_t<TA>;
    switch (kind) {
    case MatrixNorm::One: {
        T best = T(0);
        for (std::size_t j = 0; j < a.cols(); ++j) {
            const T s = norm1(a.col(j));
            if (!(s <= best)) {
                best = s;
            }
        }
        return best;
    }
    case MatrixNorm::Infinity: {
        T best = T(0);
        for (std::size_t i = 0; i < a.rows(); ++i) {
            const T s = norm1(a.row(i));
            if (!(s <= best)) {
                best = s;
            }
        }
        return best;
    }
    case MatrixNorm::MaxAbs: {
        T best = T(0);
        for (std::size_t i = 0; i < a.rows(); ++i) {
            const T s = normInf(a.row(i));
            if (!(s <= best)) {
                best = s;
            }
        }
        return best;
    }
    case MatrixNorm::Frobenius:
    default: {
        detail::ScaledSumSquares<T> acc;
        for (std::size_t i = 0; i < a.rows(); ++i) {
            for (std::size_t j = 0; j < a.cols(); ++j) {
                acc.add(a(i, j));
            }
        }
        return acc.norm();
    }
    }
}

// --- 행 · 열 연산 (기본 행 연산 — 소거 · 사용자 알고리즘용) ----------------------------------------------

template <Arithmetic T>
void swapRows(MatrixView<T> a, std::size_t r1, std::size_t r2) noexcept {
    MATHORYTA_EXPECTS(r1 < a.rows() && r2 < a.rows(), "swapRows: row out of range");
    if (r1 == r2) {
        return;
    }
    for (std::size_t j = 0; j < a.cols(); ++j) {
        std::swap(a(r1, j), a(r2, j));
    }
}

template <Arithmetic T>
void swapColumns(MatrixView<T> a, std::size_t c1, std::size_t c2) noexcept {
    MATHORYTA_EXPECTS(c1 < a.cols() && c2 < a.cols(), "swapColumns: column out of range");
    if (c1 == c2) {
        return;
    }
    for (std::size_t i = 0; i < a.rows(); ++i) {
        std::swap(a(i, c1), a(i, c2));
    }
}

template <Arithmetic T>
void scaleRow(MatrixView<T> a, std::size_t r, std::type_identity_t<T> factor) noexcept {
    MATHORYTA_EXPECTS(r < a.rows(), "scaleRow: row out of range");
    for (std::size_t j = 0; j < a.cols(); ++j) {
        a(r, j) *= factor;
    }
}

template <Arithmetic T>
void scaleColumn(MatrixView<T> a, std::size_t c, std::type_identity_t<T> factor) noexcept {
    MATHORYTA_EXPECTS(c < a.cols(), "scaleColumn: column out of range");
    for (std::size_t i = 0; i < a.rows(); ++i) {
        a(i, c) *= factor;
    }
}

// row[dst] += factor · row[src]
template <Arithmetic T>
void addScaledRow(MatrixView<T> a, std::size_t dst, std::size_t src, std::type_identity_t<T> factor) noexcept {
    MATHORYTA_EXPECTS(dst < a.rows() && src < a.rows(), "addScaledRow: row out of range");
    for (std::size_t j = 0; j < a.cols(); ++j) {
        a(dst, j) += factor * a(src, j);
    }
}

// col[dst] += factor · col[src]
template <Arithmetic T>
void addScaledColumn(MatrixView<T> a, std::size_t dst, std::size_t src, std::type_identity_t<T> factor) noexcept {
    MATHORYTA_EXPECTS(dst < a.cols() && src < a.cols(), "addScaledColumn: column out of range");
    for (std::size_t i = 0; i < a.rows(); ++i) {
        a(i, dst) += factor * a(i, src);
    }
}

// =====================================================================================================
// 소유 형식 편의 함수 (DynamicMatrix · DynamicVector)
// =====================================================================================================

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicMatrix<T, Alloc>> add(const DynamicMatrix<T, Alloc>& a, const DynamicMatrix<T, Alloc>& b) {
    DynamicMatrix<T, Alloc> out(a.rows(), a.cols(), a.get_allocator());
    if (auto r = addInto(a.view(), b.view(), out.view()); !r) {
        return std::unexpected(r.error());
    }
    return out;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicMatrix<T, Alloc>> subtract(const DynamicMatrix<T, Alloc>& a, const DynamicMatrix<T, Alloc>& b) {
    DynamicMatrix<T, Alloc> out(a.rows(), a.cols(), a.get_allocator());
    if (auto r = subtractInto(a.view(), b.view(), out.view()); !r) {
        return std::unexpected(r.error());
    }
    return out;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicMatrix<T, Alloc>> multiply(const DynamicMatrix<T, Alloc>& a, const DynamicMatrix<T, Alloc>& b) {
    if (a.cols() != b.rows()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "multiply: inner dimensions differ");
    }
    DynamicMatrix<T, Alloc> out(a.rows(), b.cols(), a.get_allocator());
    if (auto r = multiplyInto(a.view(), b.view(), out.view()); !r) {
        return std::unexpected(r.error());
    }
    return out;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicVector<T, Alloc>> multiply(const DynamicMatrix<T, Alloc>& a, const DynamicVector<T, Alloc>& x) {
    if (a.cols() != x.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "multiply: matrix-vector dimensions differ");
    }
    DynamicVector<T, Alloc> y(a.rows(), x.get_allocator());
    if (auto r = multiplyInto(a.view(), x.view(), y.view()); !r) {
        return std::unexpected(r.error());
    }
    return y;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] DynamicMatrix<T, Alloc> operator*(const DynamicMatrix<T, Alloc>& a, const DynamicMatrix<T, Alloc>& b) {
    MATHORYTA_EXPECTS(a.cols() == b.rows(), "DynamicMatrix * DynamicMatrix inner dimension mismatch");
    DynamicMatrix<T, Alloc> out(a.rows(), b.cols(), a.get_allocator());
    [[maybe_unused]] const auto r = multiplyInto(a.view(), b.view(), out.view());
    return out;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] DynamicVector<T, Alloc> operator*(const DynamicMatrix<T, Alloc>& a, const DynamicVector<T, Alloc>& x) {
    MATHORYTA_EXPECTS(a.cols() == x.size(), "DynamicMatrix * DynamicVector dimension mismatch");
    DynamicVector<T, Alloc> y(a.rows(), x.get_allocator());
    [[maybe_unused]] const auto r = multiplyInto(a.view(), x.view(), y.view());
    return y;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] DynamicMatrix<T, Alloc> transpose(const DynamicMatrix<T, Alloc>& a) {
    DynamicMatrix<T, Alloc> out(a.cols(), a.rows(), a.get_allocator());
    [[maybe_unused]] const auto r = transposeInto(a.view(), out.view());
    return out;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<T> trace(const DynamicMatrix<T, Alloc>& a) noexcept {
    return trace(a.view());
}

template <Real T, class Alloc>
[[nodiscard]] T norm(const DynamicMatrix<T, Alloc>& a, MatrixNorm kind = MatrixNorm::Frobenius) noexcept {
    return norm(a.view(), kind);
}

template <Real T, std::size_t R, std::size_t C>
[[nodiscard]] T norm(const FixedMatrix<T, R, C>& a, MatrixNorm kind = MatrixNorm::Frobenius) noexcept {
    return norm(a.view(), kind);
}

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicMatrix<T, Alloc>> hadamard(const DynamicMatrix<T, Alloc>& a, const DynamicMatrix<T, Alloc>& b) {
    DynamicMatrix<T, Alloc> out(a.rows(), a.cols(), a.get_allocator());
    if (auto r = hadamardInto(a.view(), b.view(), out.view()); !r) {
        return std::unexpected(r.error());
    }
    return out;
}

// --- 동적 벡터 ------------------------------------------------------------------------

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicVector<T, Alloc>> add(const DynamicVector<T, Alloc>& a, const DynamicVector<T, Alloc>& b) {
    DynamicVector<T, Alloc> out(a.size(), a.get_allocator());
    if (auto r = addInto(a.view(), b.view(), out.view()); !r) {
        return std::unexpected(r.error());
    }
    return out;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicVector<T, Alloc>> subtract(const DynamicVector<T, Alloc>& a, const DynamicVector<T, Alloc>& b) {
    DynamicVector<T, Alloc> out(a.size(), a.get_allocator());
    if (auto r = subtractInto(a.view(), b.view(), out.view()); !r) {
        return std::unexpected(r.error());
    }
    return out;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicVector<T, Alloc>> hadamard(const DynamicVector<T, Alloc>& a, const DynamicVector<T, Alloc>& b) {
    DynamicVector<T, Alloc> out(a.size(), a.get_allocator());
    if (auto r = hadamardInto(a.view(), b.view(), out.view()); !r) {
        return std::unexpected(r.error());
    }
    return out;
}

template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<T> dot(const DynamicVector<T, Alloc>& a, const DynamicVector<T, Alloc>& b,
                                PrecisionPolicy policy = PrecisionPolicy::Balanced) noexcept {
    return dot(a.view(), b.view(), policy);
}

template <Real T, class Alloc>
[[nodiscard]] T norm(const DynamicVector<T, Alloc>& v) noexcept {
    return norm2(v.view());
}

template <Arithmetic T, class Alloc>
[[nodiscard]] DynamicMatrix<T, Alloc> outer(const DynamicVector<T, Alloc>& a, const DynamicVector<T, Alloc>& b) {
    DynamicMatrix<T, Alloc> out(a.size(), b.size(), a.get_allocator());
    for (std::size_t i = 0; i < a.size(); ++i) {
        for (std::size_t j = 0; j < b.size(); ++j) {
            out(i, j) = a[i] * b[j];
        }
    }
    return out;
}

// 3 차원 외적 (크기가 3 이 아니면 DimensionMismatch)
template <Arithmetic T, class Alloc>
[[nodiscard]] MathResult<DynamicVector<T, Alloc>> cross(const DynamicVector<T, Alloc>& a, const DynamicVector<T, Alloc>& b) {
    if (a.size() != 3 || b.size() != 3) {
        return makeMathError(MathErrorCode::DimensionMismatch, "cross: vectors must have 3 elements");
    }
    DynamicVector<T, Alloc> r(3, a.get_allocator());
    r[0] = a[1] * b[2] - a[2] * b[1];
    r[1] = a[2] * b[0] - a[0] * b[2];
    r[2] = a[0] * b[1] - a[1] * b[0];
    return r;
}

template <Real T, class Alloc>
[[nodiscard]] MathResult<T> distance(const DynamicVector<T, Alloc>& a, const DynamicVector<T, Alloc>& b) {
    if (a.size() != b.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "distance: vector sizes differ");
    }
    detail::ScaledSumSquares<T> acc;
    for (std::size_t i = 0; i < a.size(); ++i) {
        acc.add(a[i] - b[i]);
    }
    return acc.norm();
}

template <Real T, class Alloc>
[[nodiscard]] MathResult<DynamicVector<T, Alloc>> normalize(const DynamicVector<T, Alloc>& v) {
    const T len = norm2(v.view());
    if (std::isnan(len) || std::isinf(len)) {
        return makeMathError(MathErrorCode::NonFiniteInput, "normalize: non-finite length");
    }
    if (len == T(0)) {
        return makeMathError(MathErrorCode::DivisionByZero, "normalize: zero-length vector");
    }
    return v / len;
}

template <Real T, class Alloc>
[[nodiscard]] MathResult<DynamicVector<T, Alloc>> project(const DynamicVector<T, Alloc>& v, const DynamicVector<T, Alloc>& onto) {
    if (v.size() != onto.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "project: vector sizes differ");
    }
    const T d = *dot(onto.view(), onto.view());
    if (d == T(0)) {
        return makeMathError(MathErrorCode::DivisionByZero, "project: zero-length target");
    }
    return onto * (*dot(v.view(), onto.view()) / d);
}

template <Real T, class Alloc>
[[nodiscard]] MathResult<T> angle(const DynamicVector<T, Alloc>& a, const DynamicVector<T, Alloc>& b) {
    if (a.size() != b.size()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "angle: vector sizes differ");
    }
    const T na = norm2(a.view());
    const T nb = norm2(b.view());
    if (na == T(0) || nb == T(0)) {
        return makeMathError(MathErrorCode::DivisionByZero, "angle: zero-length vector");
    }
    detail::ScaledSumSquares<T> diff;
    detail::ScaledSumSquares<T> sum;
    for (std::size_t i = 0; i < a.size(); ++i) {
        diff.add(a[i] * nb - b[i] * na);
        sum.add(a[i] * nb + b[i] * na);
    }
    return T(2) * std::atan2(diff.norm(), sum.norm());
}

// v 에서 onto 방향 성분을 뺀다 (v − proj_onto v)
template <Real T, std::size_t N>
[[nodiscard]] MathResult<FixedVector<T, N>> orthogonalize(const FixedVector<T, N>& v, const FixedVector<T, N>& onto) noexcept {
    auto p = project(v, onto);
    if (!p) {
        return std::unexpected(p.error());
    }
    return v - *p;
}

// 수정 그람-슈미트 (Modified Gram–Schmidt): 열들을 정규 직교화한 행렬을 돌려준다 (같은 크기).
// 열이 앞 열들의 선형 결합이면 (남은 노름 <= tolerance · 원래 노름) DomainError.
// 정확도: 직교성 오차 ≈ ε · κ(A). 조건수가 큰 입력은 QR (Householder, v0.2) 을 쓴다.
template <Real T, class Alloc>
[[nodiscard]] MathResult<DynamicMatrix<T, Alloc>> orthonormalizeColumns(const DynamicMatrix<T, Alloc>& a,
                                                                       T relativeTolerance = std::numeric_limits<T>::epsilon() * T(64)) {
    DynamicMatrix<T, Alloc> q = a;
    for (std::size_t j = 0; j < q.cols(); ++j) {
        auto cj = q.col(j);
        const T original = norm2(VectorView<const T>(cj));
        for (std::size_t p = 0; p < j; ++p) {
            auto cp = q.col(p);
            T r = T(0);
            for (std::size_t i = 0; i < q.rows(); ++i) {
                r += cp[i] * cj[i];
            }
            for (std::size_t i = 0; i < q.rows(); ++i) {
                cj[i] -= r * cp[i];
            }
        }
        const T remaining = norm2(VectorView<const T>(cj));
        if (!(remaining > relativeTolerance * original) || remaining == T(0)) {
            return makeMathError(MathErrorCode::DomainError, "orthonormalizeColumns: columns are linearly dependent");
        }
        for (std::size_t i = 0; i < q.rows(); ++i) {
            cj[i] /= remaining;
        }
    }
    return q;
}

} // namespace mathoryta
