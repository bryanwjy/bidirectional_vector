// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: no-exceptions

// This test file validates that
// bv::bidirectional_vector<T>::resize(size_type) provides the strong
// exception guarantee if no exception is thrown by the move constructor of T
// during the resize call. It also checks that if T's move constructor is not
// noexcept, resize provides only the basic exception guarantee.

#include "bidirectional_vector.hpp"
#include "common.h"
#include "count_new.h"
#include "increasing_allocator.h"
#include "min_allocator.h"
#include "moveonly.h"
#include "test_allocator.h"
#include "test_iterators.h"

#include <cstddef>
#include <memory>
#include <ranges>
#include <type_traits>

template <typename T, typename Alloc, std::ranges::random_access_range U>
void test_allocation_exception_for_strong_guarantee(
    bv::bidirectional_vector<T, Alloc>& v, U const& values,
    std::size_t new_size) {
    assert(v.size() == static_cast<size_t>(std::ranges::distance(values)));
    T* old_data = to_address(v.begin());
    std::size_t old_size = v.size();
    std::size_t old_cap = v.capacity();

    try {
        v.rresize(new_size);
    } catch (...) { // std::length_error, std::bad_alloc
        assert(to_address(v.begin()) == old_data);
        assert(v.size() == old_size);
        assert(v.capacity() == old_cap);
        for (std::size_t i = 0; i < v.size(); ++i)
            assert(v[i] == values[i]);
    }
}

template <typename T, typename Alloc, std::ranges::random_access_range U>
requires std::ranges::sized_range<U>
void test_default_ctor_exception_for_strong_guarantee(
    bv::bidirectional_vector<throwing_data<T>, Alloc>& v, U const& values) {
    assert(v.empty() && !std::ranges::empty(values));
    int throw_after = std::ranges::size(values) + 10;
    v.reserve(std::ranges::size(values));
    for (std::size_t i = 0; i < std::ranges::size(values); ++i)
        v.emplace_back(values[i], throw_after);

    throwing_data<T>* old_data = to_address(v.begin());
    std::size_t old_size = v.size();
    std::size_t old_cap = v.capacity();
    std::size_t new_size = old_size + 1;

    try {
        v.rresize(new_size);
    } catch (...) {
        assert(to_address(v.begin()) == old_data);
        assert(v.size() == old_size);
        assert(v.capacity() == old_cap);
        for (std::size_t i = 0; i < v.size(); ++i)
            assert(v[i].data_ == values[i]);
    }
}

template <typename T, typename Alloc, std::ranges::random_access_range U>
requires std::ranges::sized_range<U>
void test_copy_ctor_exception_for_strong_guarantee(
    bv::bidirectional_vector<throwing_data<T>, Alloc>& v, U const& values) {
    assert(v.empty() && !std::ranges::empty(values));
    int throw_after = std::ranges::size(values) +
        std::ranges::size(values) /
            2; // Trigger an exception halfway through reallocation
    v.reserve(std::ranges::size(values));
    for (std::size_t i = 0; i < std::ranges::size(values); ++i)
        v.emplace_back(values[i], throw_after);

    throwing_data<T>* old_data = to_address(v.begin());
    std::size_t old_size = v.size();
    std::size_t old_cap = v.capacity();
    std::size_t new_size = 2 * old_cap;

    try {
        v.rresize(new_size);
    } catch (...) {
        assert(to_address(v.begin()) == old_data);
        assert(v.size() == old_size);
        assert(v.capacity() == old_cap);
        for (std::size_t i = 0; i < v.size(); ++i)
            assert(v[i].data_ == values[i]);
    }
}

template <typename T, typename Alloc, std::ranges::random_access_range U>
requires std::ranges::sized_range<U>
void test_move_ctor_exception_for_basic_guarantee(
    bv::bidirectional_vector<move_only_throwing_t<T>, Alloc>& v,
    U const& values) {
    assert(v.empty() && !std::ranges::empty(values));
    int throw_after = std::ranges::size(values) +
        std::ranges::size(values) /
            2; // Trigger an exception halfway through reallocation
    v.reserve(std::ranges::size(values));
    for (std::size_t i = 0; i < std::ranges::size(values); ++i)
        v.emplace_back(values[i], throw_after);

    try {
        v.rresize(2 * v.capacity());
    } catch (...) {
        use_unspecified_but_valid_state_vector(v);
    }
}

// Check the strong exception guarantee during reallocation failures
void test_allocation_exceptions() {
    //
    // Tests for std::length_error during reallocation failures
    //
    {
        bv::bidirectional_vector<int> v;
        test_allocation_exception_for_strong_guarantee(
            v, bv::bidirectional_vector<int>(), v.max_size() + 1);
    }
    check_new_delete_called();

    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<int> v(in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, v.max_size() + 1);
    }
    check_new_delete_called();

    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<int, min_allocator<int>> v(
            in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, v.max_size() + 1);
    }
    check_new_delete_called();

    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<int, safe_allocator<int>> v(
            in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, v.max_size() + 1);
    }
    check_new_delete_called();

    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<int, test_allocator<int>> v(
            in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, v.max_size() + 1);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<int, limited_allocator<int, 100>> v(
            in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, v.max_size() + 1);
    }
    check_new_delete_called();

#if __cplusplus >= 202302L
    {
        bv::bidirectional_vector<int> in{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        bv::bidirectional_vector<int, increasing_allocator<int>> v(
            in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, v.max_size() + 1);
    }
    check_new_delete_called();
#endif

    //
    // Tests for std::bad_alloc during reallocation failures
    //
    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<int, limited_allocator<int, 100>> v(
            in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, 91);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<int, limited_allocator<int, 100>> v(
            in.begin(), in.end());
        v.reserve(30);
        test_allocation_exception_for_strong_guarantee(v, in, 61);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<MoveOnly> in(10);
        bv::bidirectional_vector<MoveOnly, limited_allocator<MoveOnly, 100>> v(
            10);
        test_allocation_exception_for_strong_guarantee(v, in, 91);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<MoveOnly> in(10);
        in.insert(in.cbegin() + 5, MoveOnly(42));
        bv::bidirectional_vector<MoveOnly, limited_allocator<MoveOnly, 100>> v(
            10);
        v.reserve(30);
        v.insert(v.cbegin() + 5, MoveOnly(42));
        test_allocation_exception_for_strong_guarantee(v, in, 61);
    }
    check_new_delete_called();

    { // Practical example: Testing with 100 integers.
        auto in = getIntegerInputs(100);
        bv::bidirectional_vector<int, limited_allocator<int, 299>> v(
            in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, 200);
    }
    check_new_delete_called();

    { // Practical example: Testing with 100 strings, each 256 characters long.
        auto const in = getStringInputsWithLength(100, 256);
        bv::bidirectional_vector<std::string,
            limited_allocator<std::string, 299>>
            v(in.begin(), in.end());
        test_allocation_exception_for_strong_guarantee(v, in, 200);
    }
    check_new_delete_called();
}

// Check the strong exception guarantee during default-constructor failures
void test_default_ctor_exceptions() {
    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<throwing_data<int>> v;
        test_default_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<throwing_data<int>,
            min_allocator<throwing_data<int>>>
            v;
        test_default_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<throwing_data<int>,
            safe_allocator<throwing_data<int>>>
            v;
        test_default_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<throwing_data<int>,
            test_allocator<throwing_data<int>>>
            v;
        test_default_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<throwing_data<int>,
            limited_allocator<throwing_data<int>, 100>>
            v;
        test_default_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

#if __cplusplus >= 202302L
    {
        bv::bidirectional_vector<int> in{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        bv::bidirectional_vector<throwing_data<int>,
            increasing_allocator<throwing_data<int>>>
            v;
        test_default_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();
#endif

    { // Practical example: Testing with 100 integers.
        auto const in = getIntegerInputs(100);
        bv::bidirectional_vector<throwing_data<int>> v;
        test_default_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    { // Practical example: Testing with 100 strings, each 256 characters long.
        auto const vin = getStringInputsWithLength(100, 256);
        bv::bidirectional_vector<std::string> in(vin.begin(), vin.end());
        bv::bidirectional_vector<throwing_data<std::string>> v;
        test_default_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();
}

// Check the strong exception guarantee during copy-constructor failures
void test_copy_ctor_exceptions() {
    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<throwing_data<int>> v;
        test_copy_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<throwing_data<int>,
            min_allocator<throwing_data<int>>>
            v;
        test_copy_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<throwing_data<int>,
            safe_allocator<throwing_data<int>>>
            v;
        test_copy_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<throwing_data<int>,
            test_allocator<throwing_data<int>>>
            v;
        test_copy_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(10, 42);
        bv::bidirectional_vector<throwing_data<int>,
            limited_allocator<throwing_data<int>, 100>>
            v;
        test_copy_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

#if __cplusplus >= 202302L
    {
        bv::bidirectional_vector<int> in{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        bv::bidirectional_vector<throwing_data<int>,
            increasing_allocator<throwing_data<int>>>
            v;
        test_copy_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();
#endif

    { // Practical example: Testing with 100 integers.
        auto const in = getIntegerInputs(100);
        bv::bidirectional_vector<throwing_data<int>> v;
        test_copy_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    { // Practical example: Testing with 100 strings, each 256 characters long.
        auto const in = getStringInputsWithLength(100, 256);
        bv::bidirectional_vector<throwing_data<std::string>> v;
        test_copy_ctor_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();
}

// Check that if T is Cpp17MoveInsertible && !Cpp17CopyInsertible, and T's
// move-ctor is not noexcept, then bv::bidirectional_vector::reserve only
// provides basic guarantee.
void test_move_ctor_exceptions() {
    {
        bv::bidirectional_vector<int> in{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        bv::bidirectional_vector<move_only_throwing_t<int>> v;
        test_move_ctor_exception_for_basic_guarantee(v, in);
    }
    check_new_delete_called();

#if __cplusplus >= 202302L
    {
        bv::bidirectional_vector<int> in{0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
        bv::bidirectional_vector<move_only_throwing_t<int>,
            increasing_allocator<move_only_throwing_t<int>>>
            v;
        test_move_ctor_exception_for_basic_guarantee(v, in);
    }
    check_new_delete_called();
#endif

    {
        // Practical example: Testing with 100 strings, each 256 characters
        // long.
        auto const in = getStringInputsWithLength(100, 256);
        bv::bidirectional_vector<move_only_throwing_t<std::string>> v;
        test_move_ctor_exception_for_basic_guarantee(v, in);
    }
    check_new_delete_called();
}

int main(int, char**) {
    test_allocation_exceptions();
    test_default_ctor_exceptions();
    test_copy_ctor_exceptions();
    test_move_ctor_exceptions();
}
