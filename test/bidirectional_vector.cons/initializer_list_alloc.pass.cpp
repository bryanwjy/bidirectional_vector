// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// bidirectional_vector(initializer_list<value_type> il, const Allocator& a =
// allocator_type());

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cassert>

constexpr bool tests() {
    {
        bv::bidirectional_vector<int, test_allocator<int>> d(
            {3, 4, 5, 6}, test_allocator<int>(3));
        assert(d.get_allocator() == test_allocator<int>(3));
        assert(d.size() == 4);
        assert(d[0] == 3);
        assert(d[1] == 4);
        assert(d[2] == 5);
        assert(d[3] == 6);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> d(
            {3, 4, 5, 6}, min_allocator<int>());
        assert(d.get_allocator() == min_allocator<int>());
        assert(d.size() == 4);
        assert(d[0] == 3);
        assert(d[1] == 4);
        assert(d[2] == 5);
        assert(d[3] == 6);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> d(
            {}, min_allocator<int>());
        assert(d.size() == 0);
        assert(d.empty());
    }
    {
        bv::bidirectional_vector<int, safe_allocator<int>> d(
            {3, 4, 5, 6}, safe_allocator<int>());
        assert(d.get_allocator() == safe_allocator<int>());
        assert(d.size() == 4);
        assert(d[0] == 3);
        assert(d[1] == 4);
        assert(d[2] == 5);
        assert(d[3] == 6);
    }
    {
        bv::bidirectional_vector<int, safe_allocator<int>> d(
            {}, safe_allocator<int>());
        assert(d.size() == 0);
        assert(d.empty());
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
