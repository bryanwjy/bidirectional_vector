// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// void shrink_to_fit();

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cassert>
#include <type_traits>

constexpr bool tests() {
    {
        bv::bidirectional_vector<int> v(100);
        v.push_back(1);
        v.shrink_to_fit();
        assert(v.capacity() == 101);
        assert(v.size() == 101);
    }
    {
        bv::bidirectional_vector<int, limited_allocator<int, 401>> v(100);
        v.push_back(1);
        v.shrink_to_fit();
        assert(v.capacity() == 101);
        assert(v.size() == 101);
    }
    if (!std::is_constant_evaluated()) {
        bv::bidirectional_vector<int, limited_allocator<int, 400>> v(100);
        v.push_back(1);
        v.shrink_to_fit();
        assert(v.size() == 101);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> v(100);
        v.push_back(1);
        v.shrink_to_fit();
        assert(v.capacity() == 101);
        assert(v.size() == 101);
    }
    {
        bv::bidirectional_vector<int, safe_allocator<int>> v(100);
        v.push_back(1);
        v.shrink_to_fit();
        assert(v.capacity() == 101);
        assert(v.size() == 101);
    }

    return true;
}

#if __cplusplus >= 202302L
// https://llvm.org/PR95161
constexpr bool test_increasing_allocator() {
    bv::bidirectional_vector<int, increasing_allocator<int>> v;
    v.push_back(1);
    assert(is_contiguous_container_asan_correct(v));
    std::size_t capacity = v.capacity();
    v.shrink_to_fit();
    assert(v.capacity() <= capacity);
    assert(v.size() == 1);
    assert(is_contiguous_container_asan_correct(v));

    return true;
}
#endif // TEST_STD_VER >= 23

int main(int, char**) {
    tests();
    static_assert(tests());
#if __cplusplus >= 202302L
    test_increasing_allocator();
    static_assert(test_increasing_allocator());
#endif

    return 0;
}
