// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// void push_back(const value_type& x);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cassert>
#include <cstddef>

constexpr bool tests() {
    {
        bv::bidirectional_vector<int> c;
        constexpr int num = 10;
        for (auto i = 0; i < num; ++i) {
            c.push_back(i);
            auto const size = i + 1;
            assert(c.size() == static_cast<size_t>(size));
            for (int j = 0; j < size; ++j)
                assert(c[j] == j);
        }
    }
    {
        // allocation growth
        // (16 -> 24 -> 36)
        // capacity (15 -> 23 -> 35)
        bv::bidirectional_vector<int, limited_allocator<int, 76>> c;
        constexpr int num = 32;
        for (auto i = 0; i < num; ++i) {
            c.push_back(i);
            auto const size = i + 1;
            assert(c.size() == static_cast<size_t>(size));
            for (int j = 0; j < size; ++j)
                assert(c[j] == j);
        }
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> c;
        constexpr int num = 10;
        for (auto i = 0; i < num; ++i) {
            c.push_back(i);
            auto const size = i + 1;
            assert(c.size() == static_cast<size_t>(size));
            for (int j = 0; j < size; ++j)
                assert(c[j] == j);
        }
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
