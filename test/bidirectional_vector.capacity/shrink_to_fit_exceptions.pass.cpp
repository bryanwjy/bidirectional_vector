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

// This test file validates that bv::bidirectional_vector<T>::shrink_to_fit
// provides the strong exception guarantee when T is Cpp17MoveInsertable and its
// move constructor does not throw exceptions during the shrink_to_fit call.
// Additionally, it checks that for move-only types where T's move constructor
// is not noexcept, only the basic exception guarantee is ensured.

#include "bidirectional_vector.hpp"
#include "common.h"
#include "min_allocator.h"
#include "moveonly.h"
#include "test_allocator.h"

#include <cstddef>

template <typename T, typename Alloc, std::ranges::random_access_range U>
requires std::ranges::sized_range<U>
void test_allocation_exception_for_strong_guarantee(
    bv::bidirectional_vector<T, Alloc>& v, U const& values) {
    assert(v.size() == std::ranges::size(values));
    T* old_data = to_address(v.begin());
    std::size_t old_size = v.size();
    std::size_t old_cap = v.capacity();

    try {
        v.shrink_to_fit();
        assert(false);
    } catch (...) {}

    // As shrink_to_fit may swallow any exceptions, we place the checks outside
    // the catch block.
    assert(to_address(v.begin()) == old_data);
    assert(v.size() == old_size);
    assert(v.capacity() == old_cap);
    for (std::size_t i = 0; i < v.size(); ++i)
        assert(v[i] == values[i]);
}

template <typename T, typename Alloc, std::ranges::random_access_range U>
requires std::ranges::sized_range<U>
void test_copy_ctor_exception_for_strong_guarantee(
    bv::bidirectional_vector<throwing_data<T>, Alloc>& v, U const& values) {
    assert(v.empty() && !std::ranges::empty(values));
    v.reserve(std::ranges::size(values) * 2);
    int throw_after = std::ranges::size(values) +
        std::ranges::size(values) /
            2; // Trigger an exception halfway through reallocation
    for (std::size_t i = 0; i < std::ranges::size(values); ++i)
        v.emplace_back(values[i], throw_after);

    throwing_data<T>* old_data = to_address(v.begin());
    std::size_t old_size = v.size();
    std::size_t old_cap = v.capacity();

    try {
        v.shrink_to_fit();
    } catch (...) {}

    assert(to_address(v.begin()) == old_data);
    assert(v.size() == old_size);
    assert(v.capacity() == old_cap);
    for (std::size_t i = 0; i < v.size(); ++i)
        assert(v[i].data_ == values[i]);
}

template <typename T, typename Alloc, std::ranges::random_access_range U>
requires std::ranges::sized_range<U>
void test_move_ctor_exception_for_basic_guarantee(
    bv::bidirectional_vector<move_only_throwing_t<T>, Alloc>& v,
    U const& values) {
    assert(v.empty() && !std::ranges::empty(values));
    v.reserve(std::ranges::size(values) * 2);
    int throw_after = std::ranges::size(values) +
        std::ranges::size(values) /
            2; // Trigger an exception halfway through reallocation
    for (std::size_t i = 0; i < std::ranges::size(values); ++i)
        v.emplace_back(values[i], throw_after);

    try {
        v.shrink_to_fit();
    } catch (...) {}
    use_unspecified_but_valid_state_vector(v);
}

// Check the strong exception guarantee during reallocation failures
void test_allocation_exceptions() {
    {
        int a[] = {1, 2, 3, 4, 5};
        bv::bidirectional_vector<int> in(a, a + sizeof(a) / sizeof(a[0]));
        bv::bidirectional_vector<int, limited_allocator<int, 101>> v;
        v.reserve(100);
        for (std::size_t i = 0; i < in.size(); ++i)
            v.push_back(in[i]);
        test_allocation_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(50, 42);
        bv::bidirectional_vector<int, limited_allocator<int, 101>> v;
        v.reserve(100);
        for (std::size_t i = 0; i < in.size(); ++i)
            v.push_back(in[i]);
        test_allocation_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<int> in(20, 42);
        bv::bidirectional_vector<int, limited_allocator<int, 102>> v(
            in.begin(), in.end());
        v.reserve(80);
        test_allocation_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<MoveOnly> in(20);
        bv::bidirectional_vector<MoveOnly, limited_allocator<MoveOnly, 102>> v(
            20);
        v.reserve(80);
        test_allocation_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    {
        bv::bidirectional_vector<MoveOnly> in(20);
        bv::bidirectional_vector<MoveOnly, limited_allocator<MoveOnly, 102>> v(
            20);
        v.reserve(80);
        in.insert(in.cbegin() + 5, MoveOnly(42));
        v.insert(v.cbegin() + 5, MoveOnly(42));
        test_allocation_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    { // Practical example: Testing with 100 integers.
        auto in = getIntegerInputs(100);
        bv::bidirectional_vector<int, limited_allocator<int, 101>> v(
            in.begin(), in.end());
        in.erase(in.end() - 10, in.end());
        v.erase(v.end() - 10, v.end());
        test_allocation_exception_for_strong_guarantee(v, in);
    }
    check_new_delete_called();

    { // Practical example: Testing with 100 strings, each 256 characters long.
        auto const in = getStringInputsWithLength(100, 256);
        bv::bidirectional_vector<std::string,
            limited_allocator<std::string, 302>>
            v(in.begin(), in.end());
        v.reserve(200);
        test_allocation_exception_for_strong_guarantee(v, in);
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

    { // Practical example: Testing with 100 integers.
        auto in = getIntegerInputs(100);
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
// move-ctor is not noexcept, then bv::bidirectional_vector::shrink_to_fit
// only provides basic guarantee.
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
    test_copy_ctor_exceptions();
    test_move_ctor_exceptions();
    return 0;
}
