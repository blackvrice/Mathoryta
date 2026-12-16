// LinearAlgebra: DynamicVector · DynamicMatrix · 할당자
#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <memory_resource>
#include <numbers>

#include <mathoryta/linalg/LinearAlgebra.hpp>

using namespace mathoryta;
using DM = DynamicMatrix<double>;
using DV = DynamicVector<double>;

TEST_CASE("DynamicMatrix: construction, identity, element access") {
    DM a(2, 3);
    CHECK(a.rows() == 2);
    CHECK(a.cols() == 3);
    CHECK(a(1, 2) == 0.0);
    DM b(2, 2, {1, 2, 3, 4});
    CHECK(b(1, 0) == 3.0);
    CHECK(b.at(0, 1) == 2.0);
    CHECK(DM::identity(3)(2, 2) == 1.0);
    CHECK(DM(2, 2, 7.0)(1, 1) == 7.0);
    DM e;
    CHECK(e.empty());
    a.resize(3, 1);
    CHECK(a.rows() == 3);
    CHECK(a.size() == 3);
    a.fill(2.0);
    CHECK(a(2, 0) == 2.0);
}

TEST_CASE("DynamicMatrix: operators and checked functions") {
    DM a(2, 2, {1, 2, 3, 4});
    DM b(2, 2, {5, 6, 7, 8});
    CHECK(a + b == DM(2, 2, {6, 8, 10, 12}));
    CHECK(b - a == DM(2, 2, {4, 4, 4, 4}));
    CHECK(a * b == DM(2, 2, {19, 22, 43, 50}));
    CHECK(a * 2.0 == DM(2, 2, {2, 4, 6, 8}));
    CHECK(-a == DM(2, 2, {-1, -2, -3, -4}));
    CHECK(a * DV{1, 1} == DV{3, 7});

    DM c(3, 2);
    CHECK(add(a, c).error().code == MathErrorCode::DimensionMismatch);
    CHECK(subtract(a, c).error().code == MathErrorCode::DimensionMismatch);
    CHECK(multiply(a, c).error().code == MathErrorCode::DimensionMismatch);
    CHECK(multiply(c, a)->rows() == 3);
    CHECK(multiply(a, DV{1, 2, 3}).error().code == MathErrorCode::DimensionMismatch);
    CHECK(*hadamard(a, b) == DM(2, 2, {5, 12, 21, 32}));
    CHECK(transpose(DM(2, 3, {1, 2, 3, 4, 5, 6})) == DM(3, 2, {1, 4, 2, 5, 3, 6}));
    CHECK(*trace(a) == 5.0);
    CHECK(trace(c).error().code == MathErrorCode::DimensionMismatch);
    CHECK(norm(a, MatrixNorm::One) == 6.0);
}

TEST_CASE("DynamicMatrix: rectangular product matches naive triple loop") {
    const std::size_t m = 37, k = 300, n = 129; // 블록 경계를 넘는 크기
    DM a(m, k), b(k, n);
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = 0; j < k; ++j) {
            a(i, j) = std::sin(static_cast<double>(i * k + j));
        }
    }
    for (std::size_t i = 0; i < k; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            b(i, j) = std::cos(static_cast<double>(i * n + j));
        }
    }
    const DM c = a * b;
    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = 0; j < n; ++j) {
            double s = 0.0;
            for (std::size_t p = 0; p < k; ++p) {
                s += a(i, p) * b(p, j);
            }
            CHECK(c(i, j) == s); // 같은 누적 순서 → 비트 단위로 같다
        }
    }
}

TEST_CASE("DynamicMatrix: integer matrices support exact arithmetic") {
    DynamicMatrix<int> a(2, 2, {1, 2, 3, 4});
    CHECK(a * a == DynamicMatrix<int>(2, 2, {7, 10, 15, 22}));
    CHECK(transpose(a)(0, 1) == 3);
}

TEST_CASE("DynamicVector: arithmetic, dot, norms, normalize, distance") {
    DV a{3, 4};
    DV b{1, 2};
    CHECK(a + b == DV{4, 6});
    CHECK(a - b == DV{2, 2});
    CHECK(a * 2.0 == DV{6, 8});
    CHECK(a / 2.0 == DV{1.5, 2.0});
    CHECK(*dot(a, b) == 11.0);
    CHECK(norm(a) == 5.0);
    CHECK(*distance(a, b) == doctest::Approx(std::sqrt(8.0)));
    CHECK((*normalize(a))[0] == doctest::Approx(0.6));
    CHECK(normalize(DV(3)).error().code == MathErrorCode::DivisionByZero);
    CHECK(dot(a, DV{1, 2, 3}).error().code == MathErrorCode::DimensionMismatch);
    CHECK(*add(a, b) == DV{4, 6});
    CHECK(*subtract(a, b) == DV{2, 2});
    CHECK(*hadamard(a, b) == DV{3, 8});
    CHECK(outer(DV{1, 2}, DV{3, 4, 5}) == DM(2, 3, {3, 4, 5, 6, 8, 10}));
    CHECK(*cross(DV{1, 0, 0}, DV{0, 1, 0}) == DV{0, 0, 1});
    CHECK(cross(a, b).error().code == MathErrorCode::DimensionMismatch);
    CHECK(*angle(DV{1, 0}, DV{0, 1}) == doctest::Approx(std::numbers::pi / 2));
    CHECK(*project(DV{1, 1}, DV{2, 0}) == DV{1, 0});
    DV r(2);
    r.resize(4);
    CHECK(r.size() == 4);
    CHECK(r.at(3) == 0.0);
}

TEST_CASE("Allocator: pmr matrices allocate from the given memory resource") {
    std::array<std::byte, 4096> buffer{};
    std::pmr::monotonic_buffer_resource arena(buffer.data(), buffer.size(), std::pmr::null_memory_resource());
    pmr::DynamicMatrix<double> a(4, 4, &arena);
    pmr::DynamicMatrix<double> b = pmr::DynamicMatrix<double>::identity(4, &arena);
    a.fill(2.0);
    auto c = multiply(a, b);
    REQUIRE(c);
    CHECK((*c)(3, 3) == 2.0);
    CHECK(c->get_allocator().resource() == &arena);
    const auto* p = reinterpret_cast<const std::byte*>(c->data());
    CHECK(p >= buffer.data());
    CHECK(p < buffer.data() + buffer.size());
    pmr::DynamicVector<double> v(4, 1.0, &arena);
    CHECK(norm(v) == 2.0);
}

TEST_CASE("orthonormalizeColumns: modified Gram-Schmidt") {
    DM a(3, 2, {1, 1,
                1, 0,
                0, 1});
    auto q = orthonormalizeColumns(a);
    REQUIRE(q);
    const DM qtq = transpose(*q) * *q;
    CHECK(qtq(0, 0) == doctest::Approx(1.0));
    CHECK(qtq(1, 1) == doctest::Approx(1.0));
    CHECK(std::abs(qtq(0, 1)) < 1e-15);
    DM dep(3, 2, {1, 2, 1, 2, 1, 2});
    CHECK(orthonormalizeColumns(dep).error().code == MathErrorCode::DomainError);
}
