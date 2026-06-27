// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// void pop_front();

#include "bidirectional_vector.hpp"
#include "min_allocator.h"

#include <cassert>

constexpr bool tests() {
    {
        bv::bidirectional_vector<int> c;
        c.push_front(1);
        assert(c.size() == 1);
        c.pop_front();
        assert(c.size() == 0);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> c;
        c.push_front(1);
        assert(c.size() == 1);
        c.pop_front();
        assert(c.size() == 0);
    }

    { // LWG 526
        int arr[] = {4, 3, 2, 1, 0};
        int sz = 5;
        bv::bidirectional_vector<int> c(arr, arr + sz);
        while (c.size() < c.capacity())
            c.push_front(sz++);
        c.push_front(c.back());
        assert(c.front() == 0);
        for (int i = 0; i < sz; ++i)
            assert(c[-1 - i] == i);
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
