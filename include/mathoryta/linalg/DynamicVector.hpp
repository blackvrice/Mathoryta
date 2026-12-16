#pragma once
// 동적 크기 벡터 (LinearAlgebra 모듈). docs/API.md "LinearAlgebra · DynamicVector".
//
// DynamicVector<T, Alloc = std::allocator<T>>: 연속 힙 저장 (std::vector<T, Alloc>). 크기는 실행 시간에 정한다.
//   - 사용자 정의 할당자 지원. pmr::DynamicVector<T> 는 std::pmr::polymorphic_allocator — Axiontela Memory 의
//     Arena · TrackingResource (std::pmr::memory_resource) 를 그대로 쓸 수 있다.
//   - 새 원소는 0 으로 초기화한다.
//   - 연산자 (+ - ) 는 크기가 다르면 MATHORYTA_EXPECTS 로 중단한다. 검사 결과를 받으려면 linalg/Operations.hpp 의
//     add · subtract (MathResult) 를 쓴다.
//   - view() 로 VectorView 를 얻어 커널 (Operations.hpp) 에 넘긴다 — 복사 없음.
//
// 스레드 안전: std::vector 와 같다 (서로 다른 객체는 동시에 써도 된다).

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <memory>
#include <memory_resource>
#include <span>
#include <utility>
#include <vector>

#include <mathoryta/base/MathError.hpp>
#include <mathoryta/linalg/VectorView.hpp>

namespace mathoryta::inline MATHORYTA_ABI_NAMESPACE {

template <Arithmetic T, class Alloc = std::allocator<T>>
class DynamicVector {
public:
    using value_type = T;
    using size_type = std::size_t;
    using allocator_type = Alloc;
    using iterator = typename std::vector<T, Alloc>::iterator;
    using const_iterator = typename std::vector<T, Alloc>::const_iterator;

    DynamicVector() = default;
    explicit DynamicVector(const Alloc& alloc) : m_data(alloc) {}
    explicit DynamicVector(size_type n, const Alloc& alloc = Alloc()) : m_data(n, T(0), alloc) {}
    DynamicVector(size_type n, T value, const Alloc& alloc = Alloc()) : m_data(n, value, alloc) {}
    DynamicVector(std::initializer_list<T> values, const Alloc& alloc = Alloc()) : m_data(values, alloc) {}
    explicit DynamicVector(std::span<const T> values, const Alloc& alloc = Alloc())
        : m_data(values.begin(), values.end(), alloc) {}
    explicit DynamicVector(VectorView<const T> values, const Alloc& alloc = Alloc()) : m_data(alloc) {
        m_data.resize(values.size());
        for (size_type i = 0; i < values.size(); ++i) {
            m_data[i] = values[i];
        }
    }

    [[nodiscard]] size_type size() const noexcept { return m_data.size(); }
    [[nodiscard]] bool empty() const noexcept { return m_data.empty(); }
    [[nodiscard]] T* data() noexcept { return m_data.data(); }
    [[nodiscard]] const T* data() const noexcept { return m_data.data(); }
    [[nodiscard]] allocator_type get_allocator() const noexcept { return m_data.get_allocator(); }

    [[nodiscard]] T& operator[](size_type i) noexcept { return m_data[i]; }
    [[nodiscard]] const T& operator[](size_type i) const noexcept { return m_data[i]; }
    [[nodiscard]] T& at(size_type i) noexcept {
        MATHORYTA_EXPECTS(i < m_data.size(), "DynamicVector index out of range");
        return m_data[i];
    }
    [[nodiscard]] const T& at(size_type i) const noexcept {
        MATHORYTA_EXPECTS(i < m_data.size(), "DynamicVector index out of range");
        return m_data[i];
    }

    [[nodiscard]] iterator begin() noexcept { return m_data.begin(); }
    [[nodiscard]] iterator end() noexcept { return m_data.end(); }
    [[nodiscard]] const_iterator begin() const noexcept { return m_data.begin(); }
    [[nodiscard]] const_iterator end() const noexcept { return m_data.end(); }

    [[nodiscard]] VectorView<T> view() noexcept { return VectorView<T>(m_data.data(), m_data.size()); }
    [[nodiscard]] VectorView<const T> view() const noexcept { return VectorView<const T>(m_data.data(), m_data.size()); }
    [[nodiscard]] std::span<T> span() noexcept { return std::span<T>(m_data); }
    [[nodiscard]] std::span<const T> span() const noexcept { return std::span<const T>(m_data); }

    // 크기를 바꾼다. 남는 앞부분은 유지, 새 원소는 0. 기존 뷰는 무효가 된다.
    void resize(size_type n) { m_data.resize(n, T(0)); }
    void fill(T value) noexcept { std::fill(m_data.begin(), m_data.end(), value); }

    friend bool operator==(const DynamicVector& a, const DynamicVector& b) noexcept { return a.m_data == b.m_data; }

    DynamicVector& operator+=(const DynamicVector& o) noexcept {
        MATHORYTA_EXPECTS(size() == o.size(), "DynamicVector += size mismatch");
        for (size_type i = 0; i < size(); ++i) {
            m_data[i] += o.m_data[i];
        }
        return *this;
    }
    DynamicVector& operator-=(const DynamicVector& o) noexcept {
        MATHORYTA_EXPECTS(size() == o.size(), "DynamicVector -= size mismatch");
        for (size_type i = 0; i < size(); ++i) {
            m_data[i] -= o.m_data[i];
        }
        return *this;
    }
    DynamicVector& operator*=(T s) noexcept {
        for (auto& e : m_data) {
            e *= s;
        }
        return *this;
    }
    DynamicVector& operator/=(T s) noexcept {
        for (auto& e : m_data) {
            e /= s;
        }
        return *this;
    }
    [[nodiscard]] friend DynamicVector operator+(DynamicVector a, const DynamicVector& b) { return std::move(a += b); }
    [[nodiscard]] friend DynamicVector operator-(DynamicVector a, const DynamicVector& b) { return std::move(a -= b); }
    [[nodiscard]] friend DynamicVector operator*(DynamicVector a, T s) { return std::move(a *= s); }
    [[nodiscard]] friend DynamicVector operator*(T s, DynamicVector a) { return std::move(a *= s); }
    [[nodiscard]] friend DynamicVector operator/(DynamicVector a, T s) { return std::move(a /= s); }
    [[nodiscard]] friend DynamicVector operator-(DynamicVector a) {
        for (auto& e : a.m_data) {
            e = static_cast<T>(-e);
        }
        return a;
    }

private:
    std::vector<T, Alloc> m_data;
};

namespace pmr {
template <Arithmetic T>
using DynamicVector = mathoryta::DynamicVector<T, std::pmr::polymorphic_allocator<T>>;
} // namespace pmr

} // namespace mathoryta
