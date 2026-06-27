// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// void push_back(value_type&& x);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "moveonly.h"
#include "test_allocator.h"

#include <cassert>
#include <utility>

constexpr bool tests() {
    {
        bv::bidirectional_vector<MoveOnly> c;
        constexpr auto num = 10;
        for (auto i = 0; i < num; ++i) {
            c.push_front(MoveOnly(i));
            auto const size = i + 1;
            assert(std::cmp_equal(size, c.size()));
            for (int j = 0; j < size; ++j)
                assert(c[-1 - j] == MoveOnly(j));
        }
    }
    {
        // allocation growth
        // (16 -> 24 -> 36)
        // capacity (15 -> 23 -> 35)
        bv::bidirectional_vector<MoveOnly, limited_allocator<MoveOnly, 76>> c;
        constexpr int num = 32;
        for (auto i = 0; i < num; ++i) {
            c.push_front(MoveOnly(i));
            auto const size = i + 1;
            assert(std::cmp_equal(size, c.size()));
            for (int j = 0; j < size; ++j)
                assert(c[-1 - j] == MoveOnly(j));
        }
    }
    {
        bv::bidirectional_vector<MoveOnly, min_allocator<MoveOnly>> c;
        constexpr auto num = 10;
        for (auto i = 0; i < num; ++i) {
            c.push_front(MoveOnly(i));
            auto const size = i + 1;
            assert(std::cmp_equal(size, c.size()));
            for (int j = 0; j < size; ++j)
                assert(c[-1 - j] == MoveOnly(j));
        }
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());

    return 0;
}
