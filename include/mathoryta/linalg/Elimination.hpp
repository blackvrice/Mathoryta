#pragma once
// 가우스 소거 기반 행렬식 · 역행렬 · 선형계 · 계수 · 조건수 (LinearAlgebra 모듈).
// docs/algorithms/GAUSSIAN_ELIMINATION.md
//
// 알고리즘: 부분 피벗 (partial pivoting) 가우스 소거 = PA = LU (Doolittle, 행 교환). 계수 (rank) 만 완전 피벗.
//   시간 O(n³) (역행렬 · 행렬식 · 해 하나), 공간 O(n²) 사본 (DynamicMatrix) 또는 스택 (FixedMatrix).
//   역행렬은 LU 후 단위 행렬 열마다 전진 · 후진 대입 (O(n³)).
//   LU · QR · Cholesky 분해를 공개 형식으로 내놓는 것은 v0.2 — 이 파일의 detail::lu* 는 그때 공개 API 의 바탕이 된다.
//
// 특이 행렬 정책 (LAPACK getrf 와 같다):
//   - 기본: 피벗이 정확히 0 이면 SingularMatrix. 거의 특이한 (ill-conditioned) 행렬은 성공하지만 결과의 상대 오차는
//     대략 κ(A)·ε 이다 — conditionNumber 로 확인한다.
//   - EliminationOptions::pivotTolerance (절대값) 를 주면 |피벗| <= tolerance 를 특이로 본다.
//   - 행렬식은 특이 판정을 하지 않는다: 피벗이 0 이면 0 을 돌려준다.
//   - 입력에 NaN · Inf 가 있으면 inverse · solve 는 NonFiniteInput (행렬식 · 계수는 NaN 을 전파).
//
// 스레드 안전: 순수 함수 (입력은 읽기만, 출력은 새 객체).
//
//   auto x = mathoryta::solve(A, b);                 // MathResult<DynamicVector<double>>
//   auto inv = mathoryta::inverse(FixedMatrix<double, 3, 3>{...});
//   double k = *mathoryta::conditionNumber(A);       // 1-노름 조건수 (특이하면 +Inf)

#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/base/NumericTraits.hpp>
#include <mathoryta/linalg/DynamicMatrix.hpp>
#include <mathoryta/linalg/DynamicVector.hpp>
#include <mathoryta/linalg/FixedMatrix.hpp>
#include <mathoryta/linalg/FixedVector.hpp>
#include <mathoryta/linalg/MatrixView.hpp>
#include <mathoryta/linalg/Operations.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Real T>
struct EliminationOptions {
    // 절대 피벗 허용 오차. 비어 있으면 정확히 0 인 피벗만 특이로 본다.
    std::optional<T> pivotTolerance;
};

namespace detail {

struct LuStatus {
    int sign = 1;          // 행 교환 횟수의 부호 (행렬식)
    bool singular = false; // |피벗| <= tolerance 인 열이 있었다
};

// a (n x n) 를 제자리에서 PA = LU 로 (L 은 단위 하삼각, 대각선 아래에 저장). pivots[k] = k 단계에서 바꾼 행.
// 특이 열을 만나면 그 열의 소거를 건너뛰고 계속한다 (singular = true).
template <Real T>
LuStatus luInPlace(MatrixView<T> a, std::span<std::size_t> pivots, T tolerance) noexcept {
    const std::size_t n = a.rows();
    LuStatus status;
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t p = k;
        T best = std::abs(a(k, k));
        for (std::size_t i = k + 1; i < n; ++i) {
            const T v = std::abs(a(i, k));
            if (v > best || (std::isnan(v) && !std::isnan(best))) {
                best = v;
                p = i;
            }
        }
        pivots[k] = p;
        if (p != k) {
            for (std::size_t j = 0; j < n; ++j) {
                std::swap(a(k, j), a(p, j));
            }
            status.sign = -status.sign;
        }
        const T pivot = a(k, k);
        if (std::abs(pivot) <= tolerance) {
            status.singular = true;
            continue;
        }
        for (std::size_t i = k + 1; i < n; ++i) {
            const T factor = a(i, k) / pivot;
            a(i, k) = factor;
            if (factor == T(0)) {
                continue;
            }
            for (std::size_t j = k + 1; j < n; ++j) {
                a(i, j) -= factor * a(k, j);
            }
        }
    }
    return status;
}

// LU (luInPlace 결과) 로 b (n x m, 열마다 우변) 를 제자리에서 풀어 x 로 바꾼다
template <Real T>
void luSolveInPlace(MatrixView<const T> lu, std::span<const std::size_t> pivots, MatrixView<T> b) noexcept {
    const std::size_t n = lu.rows();
    for (std::size_t k = 0; k < n; ++k) {
        if (pivots[k] != k) {
            for (std::size_t j = 0; j < b.cols(); ++j) {
                std::swap(b(k, j), b(pivots[k], j));
            }
        }
    }
    for (std::size_t c = 0; c < b.cols(); ++c) {
        // 전진 대입 (L 의 대각선 = 1)
        for (std::size_t i = 1; i < n; ++i) {
            T s = b(i, c);
            for (std::size_t k = 0; k < i; ++k) {
                s -= lu(i, k) * b(k, c);
            }
            b(i, c) = s;
        }
        // 후진 대입
        for (std::size_t ii = n; ii-- > 0;) {
            T s = b(ii, c);
            for (std::size_t k = ii + 1; k < n; ++k) {
                s -= lu(ii, k) * b(k, c);
            }
            b(ii, c) = s / lu(ii, ii);
        }
    }
}

// 완전 피벗 소거로 계수 (a 를 덮어쓴다)
template <Real T>
std::size_t rankInPlace(MatrixView<T> a, T tolerance) noexcept {
    const std::size_t m = a.rows();
    const std::size_t n = a.cols();
    std::size_t r = 0;
    for (; r < m && r < n; ++r) {
        std::size_t pr = r, pc = r;
        T best = T(-1);
        for (std::size_t i = r; i < m; ++i) {
            for (std::size_t j = r; j < n; ++j) {
                const T v = std::abs(a(i, j));
                if (v > best) {
                    best = v;
                    pr = i;
                    pc = j;
                }
            }
        }
        if (!(best > tolerance)) {
            break;
        }
        for (std::size_t j = 0; j < n; ++j) {
            std::swap(a(r, j), a(pr, j));
        }
        for (std::size_t i = 0; i < m; ++i) {
            std::swap(a(i, r), a(i, pc));
        }
        const T pivot = a(r, r);
        for (std::size_t i = r + 1; i < m; ++i) {
            const T factor = a(i, r) / pivot;
            for (std::size_t j = r; j < n; ++j) {
                a(i, j) -= factor * a(r, j);
            }
        }
    }
    return r;
}

template <Real T>
[[nodiscard]] bool allFinite(MatrixView<const T> a) noexcept {
    for (std::size_t i = 0; i < a.rows(); ++i) {
        for (std::size_t j = 0; j < a.cols(); ++j) {
            if (!std::isfinite(a(i, j))) {
                return false;
            }
        }
    }
    return true;
}

template <Real T>
[[nodiscard]] T toleranceOf(const EliminationOptions<T>& options) noexcept {
    return options.pivotTolerance ? *options.pivotTolerance : T(0);
}

} // namespace detail

#define MATHORYTA_LINALG_EXTERN_ELIMINATION(T)                                                                    \
    extern template detail::LuStatus detail::luInPlace<T>(MatrixView<T>, std::span<std::size_t>, T) noexcept;     \
    extern template void detail::luSolveInPlace<T>(MatrixView<const T>, std::span<const std::size_t>,              \
                                                   MatrixView<T>) noexcept;                                        \
    extern template std::size_t detail::rankInPlace<T>(MatrixView<T>, T) noexcept;
MATHORYTA_LINALG_EXTERN_ELIMINATION(float)
MATHORYTA_LINALG_EXTERN_ELIMINATION(double)
MATHORYTA_LINALG_EXTERN_ELIMINATION(long double)
#undef MATHORYTA_LINALG_EXTERN_ELIMINATION

// =====================================================================================================
// 행렬식
// =====================================================================================================

// 정사각이 아니면 DimensionMismatch. 0 x 0 행렬의 행렬식은 1.
template <class TA>
    requires Real<std::remove_const_t<TA>>
[[nodiscard]] MathResult<std::remove_const_t<TA>> determinant(MatrixView<TA> a) {
    using T = std::remove_const_t<TA>;
    if (!a.isSquare()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "determinant: matrix must be square");
    }
    const std::size_t n = a.rows();
    DynamicMatrix<T> lu = DynamicMatrix<T>::fromView(MatrixView<const T>(a));
    std::vector<std::size_t> pivots(n);
    const detail::LuStatus st = detail::luInPlace<T>(lu.view(), pivots, T(0));
    if (st.singular) {
        // 피벗이 정확히 0 — NaN 이 있었다면 그대로 전파
        for (std::size_t i = 0; i < n; ++i) {
            if (std::isnan(lu(i, i))) {
                return lu(i, i);
            }
        }
        return T(0);
    }
    T det = static_cast<T>(st.sign);
    for (std::size_t i = 0; i < n; ++i) {
        det *= lu(i, i);
    }
    return det;
}

template <Real T, class Alloc>
[[nodiscard]] MathResult<T> determinant(const DynamicMatrix<T, Alloc>& a) {
    return determinant(a.view());
}

// 고정 크기: 1 · 2 · 3 차는 닫힌 식 (여인수 전개), 그 이상은 스택 위 부분 피벗 LU. 할당 없음.
template <Real T, std::size_t N>
[[nodiscard]] T determinant(const FixedMatrix<T, N, N>& m) noexcept {
    if constexpr (N == 1) {
        return m(0, 0);
    } else if constexpr (N == 2) {
        return m(0, 0) * m(1, 1) - m(0, 1) * m(1, 0);
    } else if constexpr (N == 3) {
        return m(0, 0) * (m(1, 1) * m(2, 2) - m(1, 2) * m(2, 1)) - m(0, 1) * (m(1, 0) * m(2, 2) - m(1, 2) * m(2, 0)) +
               m(0, 2) * (m(1, 0) * m(2, 1) - m(1, 1) * m(2, 0));
    } else {
        FixedMatrix<T, N, N> lu = m;
        std::array<std::size_t, N> pivots{};
        const detail::LuStatus st = detail::luInPlace<T>(lu.view(), pivots, T(0));
        if (st.singular) {
            return T(0);
        }
        T det = static_cast<T>(st.sign);
        for (std::size_t i = 0; i < N; ++i) {
            det *= lu(i, i);
        }
        return det;
    }
}

// =====================================================================================================
// 역행렬 · 선형계
// =====================================================================================================

template <Real T, class Alloc>
[[nodiscard]] MathResult<DynamicMatrix<T, Alloc>> inverse(const DynamicMatrix<T, Alloc>& a, EliminationOptions<T> options = {}) {
    if (!a.isSquare()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "inverse: matrix must be square");
    }
    if (!detail::allFinite<T>(a.view())) {
        return makeMathError(MathErrorCode::NonFiniteInput, "inverse: matrix contains NaN or Inf");
    }
    const std::size_t n = a.rows();
    DynamicMatrix<T, Alloc> lu = a;
    std::vector<std::size_t> pivots(n);
    if (detail::luInPlace<T>(lu.view(), pivots, detail::toleranceOf(options)).singular) {
        return makeMathError(MathErrorCode::SingularMatrix, "inverse: zero (or below-tolerance) pivot");
    }
    auto inv = DynamicMatrix<T, Alloc>::identity(n, a.get_allocator());
    detail::luSolveInPlace<T>(lu.view(), pivots, inv.view());
    return inv;
}

template <Real T, std::size_t N>
[[nodiscard]] MathResult<FixedMatrix<T, N, N>> inverse(const FixedMatrix<T, N, N>& a, EliminationOptions<T> options = {}) noexcept {
    if (!detail::allFinite<T>(a.view())) {
        return makeMathError(MathErrorCode::NonFiniteInput, "inverse: matrix contains NaN or Inf");
    }
    FixedMatrix<T, N, N> lu = a;
    std::array<std::size_t, N> pivots{};
    if (detail::luInPlace<T>(lu.view(), pivots, detail::toleranceOf(options)).singular) {
        return makeMathError(MathErrorCode::SingularMatrix, "inverse: zero (or below-tolerance) pivot");
    }
    auto inv = FixedMatrix<T, N, N>::identity();
    detail::luSolveInPlace<T>(MatrixView<const T>(lu.view()), pivots, inv.view());
    return inv;
}

// A X = B (B 의 열마다 해)
template <Real T, class Alloc>
[[nodiscard]] MathResult<DynamicMatrix<T, Alloc>> solve(const DynamicMatrix<T, Alloc>& a, const DynamicMatrix<T, Alloc>& b,
                                                       EliminationOptions<T> options = {}) {
    if (!a.isSquare() || b.rows() != a.rows()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "solve: A must be square and B must have A.rows() rows");
    }
    if (!detail::allFinite<T>(a.view()) || !detail::allFinite<T>(b.view())) {
        return makeMathError(MathErrorCode::NonFiniteInput, "solve: input contains NaN or Inf");
    }
    DynamicMatrix<T, Alloc> lu = a;
    std::vector<std::size_t> pivots(a.rows());
    if (detail::luInPlace<T>(lu.view(), pivots, detail::toleranceOf(options)).singular) {
        return makeMathError(MathErrorCode::SingularMatrix, "solve: zero (or below-tolerance) pivot");
    }
    DynamicMatrix<T, Alloc> x = b;
    detail::luSolveInPlace<T>(lu.view(), pivots, x.view());
    return x;
}

// A x = b
template <Real T, class Alloc>
[[nodiscard]] MathResult<DynamicVector<T, Alloc>> solve(const DynamicMatrix<T, Alloc>& a, const DynamicVector<T, Alloc>& b,
                                                       EliminationOptions<T> options = {}) {
    if (!a.isSquare() || b.size() != a.rows()) {
        return makeMathError(MathErrorCode::DimensionMismatch, "solve: A must be square and b must have A.rows() elements");
    }
    if (!detail::allFinite<T>(a.view()) || !isFinite<T>(b.span())) {
        return makeMathError(MathErrorCode::NonFiniteInput, "solve: input contains NaN or Inf");
    }
    DynamicMatrix<T, Alloc> lu = a;
    std::vector<std::size_t> pivots(a.rows());
    if (detail::luInPlace<T>(lu.view(), pivots, detail::toleranceOf(options)).singular) {
        return makeMathError(MathErrorCode::SingularMatrix, "solve: zero (or below-tolerance) pivot");
    }
    DynamicVector<T, Alloc> x = b;
    detail::luSolveInPlace<T>(lu.view(), pivots, MatrixView<T>(x.data(), x.size(), 1, 1, 1));
    return x;
}

template <Real T, std::size_t N>
[[nodiscard]] MathResult<FixedVector<T, N>> solve(const FixedMatrix<T, N, N>& a, const FixedVector<T, N>& b,
                                                 EliminationOptions<T> options = {}) noexcept {
    if (!detail::allFinite<T>(a.view()) || !isFinite<T>(std::span<const T>(b.elements))) {
        return makeMathError(MathErrorCode::NonFiniteInput, "solve: input contains NaN or Inf");
    }
    FixedMatrix<T, N, N> lu = a;
    std::array<std::size_t, N> pivots{};
    if (detail::luInPlace<T>(lu.view(), pivots, detail::toleranceOf(options)).singular) {
        return makeMathError(MathErrorCode::SingularMatrix, "solve: zero (or below-tolerance) pivot");
    }
    FixedVector<T, N> x = b;
    detail::luSolveInPlace<T>(MatrixView<const T>(lu.view()), pivots, MatrixView<T>(x.data(), N, 1, 1, 1));
    return x;
}

// =====================================================================================================
// 계수 · 조건수
// =====================================================================================================

// 완전 피벗 소거의 계수. tolerance 가 없으면 max(m, n) · ε · max|a| (수치적 계수).
// SVD 기반 계수 (더 견고함) 는 v0.2.
template <class TA>
    requires Real<std::remove_const_t<TA>>
[[nodiscard]] std::size_t rank(MatrixView<TA> a, std::optional<std::remove_const_t<TA>> tolerance = std::nullopt) {
    using T = std::remove_const_t<TA>;
    if (a.empty()) {
        return 0;
    }
    DynamicMatrix<T> work = DynamicMatrix<T>::fromView(MatrixView<const T>(a));
    const T tol = tolerance ? *tolerance
                            : static_cast<T>(a.rows() > a.cols() ? a.rows() : a.cols()) * std::numeric_limits<T>::epsilon() *
                                  norm(MatrixView<const T>(a), MatrixNorm::MaxAbs);
    return detail::rankInPlace<T>(work.view(), tol);
}

template <Real T, class Alloc>
[[nodiscard]] std::size_t rank(const DynamicMatrix<T, Alloc>& a, std::type_identity_t<std::optional<T>> tolerance = std::nullopt) {
    return rank(a.view(), tolerance);
}

// κ(A) = ‖A‖ · ‖A⁻¹‖ (기본 1-노름). 역행렬을 실제로 구한다 (O(n³)) — 추정기 (Hager) 는 v0.2.
// 특이 행렬 (피벗 0) 이면 +Inf. 정사각이 아니면 DimensionMismatch, NaN · Inf 면 NonFiniteInput.
template <Real T, class Alloc>
[[nodiscard]] MathResult<T> conditionNumber(const DynamicMatrix<T, Alloc>& a, MatrixNorm kind = MatrixNorm::One) {
    auto inv = inverse(a);
    if (!inv) {
        if (inv.error().code == MathErrorCode::SingularMatrix) {
            return std::numeric_limits<T>::infinity();
        }
        return std::unexpected(inv.error());
    }
    return norm(a.view(), kind) * norm(inv->view(), kind);
}

template <Real T, std::size_t N>
[[nodiscard]] MathResult<T> conditionNumber(const FixedMatrix<T, N, N>& a, MatrixNorm kind = MatrixNorm::One) noexcept {
    auto inv = inverse(a);
    if (!inv) {
        if (inv.error().code == MathErrorCode::SingularMatrix) {
            return std::numeric_limits<T>::infinity();
        }
        return std::unexpected(inv.error());
    }
    return norm(a.view(), kind) * norm(inv->view(), kind);
}

} // namespace mathoryta
