// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// <vector>

// size_type capacity() const;

#include "bidirectional_vector.hpp"
#include "min_allocator.h"

#include <cassert>

constexpr bool tests() {
    {
        bv::bidirectional_vector<int> v;
        assert(v.capacity() == 0);
    }
    {
        bv::bidirectional_vector<int> v(100);
        assert(v.capacity() == 100);
        v.push_back(0);
        assert(v.capacity() > 101);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> v;
        assert(v.capacity() == 0);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> v(100);
        assert(v.capacity() == 100);
        v.push_back(0);
        assert(v.capacity() > 101);
    }

    {
        bv::bidirectional_vector<int> v(100);
        assert(v.capacity() == 100);
        v.push_front(0);
        assert(v.capacity() > 101);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> v(100);
        assert(v.capacity() == 100);
        v.push_front(0);
        assert(v.capacity() > 101);
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
