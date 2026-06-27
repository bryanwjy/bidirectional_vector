// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "bidirectional_vector.hpp"
#include "test_allocator.h"

#include <cassert>

constexpr bool test() {
    {
        std::allocator<int> alloc;
        bv::bidirectional_vector<int> const v(alloc);
        assert(v.get_allocator() == alloc);
    }
    {
        other_allocator<int> alloc(1);
        bv::bidirectional_vector<int, other_allocator<int>> const v(alloc);
        assert(v.get_allocator() == alloc);
    }

    return true;
}

int main(int, char**) {
    test();
    static_assert(test());

    return 0;
}
