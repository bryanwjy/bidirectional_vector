// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite++

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// void rclear() noexcept;

#include "bidirectional_vector.hpp"
#include "min_allocator.h"

#include <cassert>

constexpr bool tests() {
    {
        int a[] = {1, 2, 3};
        bv::bidirectional_vector<int> c(a, a + 3);
        ASSERT_NOEXCEPT(c.rclear());
        c.rclear();
        assert(c.empty());
    }
    {
        int a[] = {1, 2, 3};
        bv::bidirectional_vector<int, min_allocator<int>> c(a, a + 3);
        ASSERT_NOEXCEPT(c.rclear());
        c.rclear();
        assert(c.empty());
    }
    {
        int a[] = {1, 2, 3};
        bv::bidirectional_vector<int, safe_allocator<int>> c(a, a + 3);
        ASSERT_NOEXCEPT(c.rclear());
        c.rclear();
        assert(c.empty());
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
