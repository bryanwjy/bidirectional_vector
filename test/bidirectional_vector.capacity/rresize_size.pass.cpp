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

// void resize(size_type sz);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "moveonly.h"
#include "test_allocator.h"

#include <cassert>

constexpr bool tests() {
    {
        bv::bidirectional_vector<int> v(100);
        v.rresize(50);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
    }
    {
        bv::bidirectional_vector<int, limited_allocator<int, 300 + 2>> v(100);
        v.rresize(50);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
    }
    {
        bv::bidirectional_vector<MoveOnly> v(100);
        v.rresize(50);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
    }
    {
        // add 2, 1 extra for each live allocation
        bv::bidirectional_vector<MoveOnly, limited_allocator<MoveOnly, 300 + 2>>
            v(100);
        v.rresize(50);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
    }
    {
        bv::bidirectional_vector<MoveOnly, min_allocator<MoveOnly>> v(100);
        v.rresize(50);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
    }
    {
        bv::bidirectional_vector<int, safe_allocator<int>> v(100);
        v.rresize(50);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
