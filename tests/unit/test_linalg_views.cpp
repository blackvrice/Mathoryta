// LinearAlgebra: VectorView · MatrixView · 뷰 커널 · 별칭 검사
#include <doctest/doctest.h>

#include <array>
#include <numeric>
#include <vector>

#include <mathoryta/linalg/LinearAlgebra.hpp>

using namespace mathoryta;

TEST_CASE("VectorView: strided access over an external buffer") {
    std::vector<double> buf(30);
    std::iota(buf.begin(), buf.end(), 0.0);
    VectorView<double> v(buf.data(), 10, 3);
    CHECK(v.size() == 10);
    CHECK(v[9] == 27.0);
    CHECK_FALSE(v.isContiguous());
    CHECK(v.subview(2, 3)[0] == 6.0);
    VectorView<const double> cv = v; // 암시적 const 변환
    CHECK(cv.at(1) == 3.0);
    VectorView<double> c{std::span<double>(buf)};
    CHECK(c.isContiguous());
    CHECK(c.span().size() == 30);
}

TEST_CASE("MatrixView: row-major, column-major, transposed, block, row, col, diagonal") {
    std::array<float, 12> buf{};
    std::iota(buf.begin(), buf.end(), 0.0f);
    auto rm = MatrixView<float>::rowMajor(buf.data(), 3, 4);
    CHECK(rm(1, 2) == 6.0f);
    CHECK(rm.isContiguousRowMajor());
    auto cm = MatrixView<float>::columnMajor(buf.data(), 3, 4);
    CHECK(cm(1, 2) == 7.0f);
    CHECK_FALSE(cm.isContiguousRowMajor());
    auto t = rm.transposed();
    CHECK(t.rows() == 4);
    CHECK(t(2, 1) == 6.0f);
    auto blk = rm.block(1, 1, 2, 2);
    CHECK(blk(0, 0) == 5.0f);
    CHECK(blk(1, 1) == 10.0f);
    CHECK(rm.row(2)[3] == 11.0f);
    CHECK(rm.col(1)[2] == 9.0f);
    CHECK(rm.diagonal().size() == 3);
    CHECK(rm.diagonal()[2] == 10.0f);
    auto w = MatrixView<float>::withOrder(buf.data(), 3, 4, StorageOrder::ColumnMajor);
    CHECK(w(1, 2) == cm(1, 2));
}

TEST_CASE("Views: column-major input gives the same product as row-major") {
    // 같은 행렬을 두 저장 순서로
    const std::array<double, 6> aRow{1, 2, 3, 4, 5, 6}; // 2 x 3
    const std::array<double, 6> aCol{1, 4, 2, 5, 3, 6};
    const std::array<double, 6> b{7, 8, 9, 10, 11, 12}; // 3 x 2 행 우선
    std::array<double, 4> c1{}, c2{};
    auto A1 = MatrixView<const double>::rowMajor(aRow.data(), 2, 3);
    auto A2 = MatrixView<const double>::columnMajor(aCol.data(), 2, 3);
    auto B = MatrixView<const double>::rowMajor(b.data(), 3, 2);
    REQUIRE(multiplyInto(A1, B, MatrixView<double>::rowMajor(c1.data(), 2, 2)));
    REQUIRE(multiplyInto(A2, B, MatrixView<double>::rowMajor(c2.data(), 2, 2)));
    CHECK(c1 == c2);
    CHECK(c1 == std::array<double, 4>{58, 64, 139, 154});
}

TEST_CASE("Views: multiplyInto alpha/beta follows BLAS semantics") {
    DynamicMatrix<double> a(2, 2, {1, 2, 3, 4});
    DynamicMatrix<double> c(2, 2, {1, 1, 1, 1});
    REQUIRE(multiplyInto(a.view(), DynamicMatrix<double>::identity(2).view(), c.view(), 2.0, 1.0));
    CHECK(c == DynamicMatrix<double>(2, 2, {3, 5, 7, 9}));
    // beta = 0 이면 C 의 NaN 을 읽지 않는다
    DynamicMatrix<double> n(2, 2, std::numeric_limits<double>::quiet_NaN());
    REQUIRE(multiplyInto(a.view(), a.view(), n.view(), 1.0, 0.0));
    CHECK(n == a * a);
    // 보폭 경로 (열 우선 C) 에서도
    std::array<double, 4> colC{};
    REQUIRE(multiplyInto(a.view(), a.view(), MatrixView<double>::columnMajor(colC.data(), 2, 2), 3.0, 0.0));
    CHECK(colC[1] == 3.0 * 15.0);
}

TEST_CASE("Views: aliasing is rejected where it would corrupt results") {
    DynamicMatrix<double> a(3, 3, 1.0);
    CHECK(multiplyInto(a.view(), a.view(), a.view()).error().code == MathErrorCode::AliasingViolation);
    CHECK(transposeInto(a.view(), a.view()).error().code == MathErrorCode::AliasingViolation);
    // 원소 단위 연산: 정확히 같은 뷰는 제자리 허용, 부분 겹침은 거부
    REQUIRE(addInto(a.view(), a.view(), a.view()));
    CHECK(a(2, 2) == 2.0);
    std::vector<double> buf(10, 1.0);
    VectorView<double> x(buf.data(), 5);
    VectorView<double> shifted(buf.data() + 1, 5);
    CHECK(addInto(x, x, shifted).error().code == MathErrorCode::AliasingViolation);
    CHECK(axpy(2.0, x, shifted).error().code == MathErrorCode::AliasingViolation);
    REQUIRE(scaleInto(x, 3.0, x));
    CHECK(buf[0] == 3.0);
    CHECK(mayAlias(x, shifted));
    CHECK_FALSE(mayAlias(VectorView<double>(buf.data(), 2), VectorView<double>(buf.data() + 5, 2)));
}

TEST_CASE("Views: vector kernels and dimension checks") {
    std::vector<double> xs{1, 2, 3};
    std::vector<double> ys{4, 5, 6};
    std::vector<double> out(3);
    VectorView<double> x(xs.data(), 3), y(ys.data(), 3), o(out.data(), 3);
    REQUIRE(addInto(x, y, o));
    CHECK(out == std::vector<double>{5, 7, 9});
    REQUIRE(subtractInto(y, x, o));
    CHECK(out == std::vector<double>{3, 3, 3});
    REQUIRE(hadamardInto(x, y, o));
    CHECK(out == std::vector<double>{4, 10, 18});
    REQUIRE(axpy(2.0, x, y));
    CHECK(ys == std::vector<double>{6, 9, 12});
    CHECK(*dot(x, VectorView<const double>(xs.data(), 3)) == 14.0);
    CHECK(norm2(x) == doctest::Approx(std::sqrt(14.0)));
    CHECK(norm1(x) == 6.0);
    CHECK(normInf(x) == 3.0);
    CHECK(addInto(x, VectorView<double>(ys.data(), 2), o).error().code == MathErrorCode::DimensionMismatch);
    std::vector<double> mv(2);
    DynamicMatrix<double> m(2, 3, {1, 0, 0, 0, 1, 0});
    REQUIRE(multiplyInto(m.view(), x, VectorView<double>(mv.data(), 2)));
    CHECK(mv == std::vector<double>{1, 2});
    CHECK(multiplyInto(m.view(), VectorView<double>(xs.data(), 2), VectorView<double>(mv.data(), 2)).error().code ==
          MathErrorCode::DimensionMismatch);
}

TEST_CASE("Views: transposeInPlace and row/column operations") {
    DynamicMatrix<double> m(3, 3, {1, 2, 3, 4, 5, 6, 7, 8, 9});
    REQUIRE(transposeInPlace(m.view()));
    CHECK(m(0, 2) == 7.0);
    CHECK(transposeInPlace(DynamicMatrix<double>(2, 3).view()).error().code == MathErrorCode::DimensionMismatch);
    swapRows(m.view(), 0, 2);
    CHECK(m(0, 0) == 3.0);
    swapColumns(m.view(), 0, 1);
    CHECK(m(0, 0) == 6.0);
    scaleRow(m.view(), 1, 2.0);
    scaleColumn(m.view(), 2, 0.0);
    addScaledRow(m.view(), 0, 1, 1.0);
    addScaledColumn(m.view(), 2, 0, 1.0);
    CHECK(m(1, 2) == m(1, 0));
}

TEST_CASE("Views: matrix norms handle extreme values") {
    DynamicMatrix<double> big(2, 2, 1e200);
    CHECK(norm(big, MatrixNorm::Frobenius) == doctest::Approx(2e200));
    DynamicMatrix<double> nanm(2, 2, 1.0);
    nanm(1, 1) = std::numeric_limits<double>::quiet_NaN();
    CHECK(std::isnan(norm(nanm, MatrixNorm::Frobenius)));
    CHECK(std::isnan(norm(nanm, MatrixNorm::MaxAbs)));
}

#if defined(__cpp_lib_mdspan)
TEST_CASE("MatrixView: converts to std::mdspan when the standard library provides it") {
    std::array<int, 6> buf{1, 2, 3, 4, 5, 6};
    auto v = MatrixView<int>::rowMajor(buf.data(), 2, 3);
    auto md = v.transposed().toMdspan();
    CHECK(md.extent(0) == 3);
    CHECK(md[2, 1] == 6);
}
#endif
