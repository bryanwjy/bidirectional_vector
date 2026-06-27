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

// void resize(size_type sz, const value_type& x);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cassert>

constexpr bool tests() {
    {
        bv::bidirectional_vector<int> v(100);
        v.rresize(50, 1);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        assert(v == bv::bidirectional_vector<int>(50));
        v.rresize(200, 1);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
        for (unsigned i = 0; i < 50; ++i)
            assert(v[v.size() - 1 - i] == 0);
        for (unsigned i = 50; i < 200; ++i)
            assert(v[v.size() - 1 - i] == 1);
    }
    {
        // Add 1 for implementations that dynamically allocate a container
        // proxy.
        bv::bidirectional_vector<int, limited_allocator<int, 300 + 2>> v(100);
        v.rresize(50, 1);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200, 1);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> v(100);
        v.rresize(50, 1);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        assert((v == bv::bidirectional_vector<int, min_allocator<int>>(50)));
        v.rresize(200, 1);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
        for (unsigned i = 0; i < 50; ++i)
            assert(v[v.size() - 1 - i] == 0);
        for (unsigned i = 50; i < 200; ++i)
            assert(v[v.size() - 1 - i] == 1);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> v(100);
        v.rresize(50, 1);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200, 1);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
    }
    {
        bv::bidirectional_vector<int, safe_allocator<int>> v(100);
        v.rresize(50, 1);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        assert((v == bv::bidirectional_vector<int, safe_allocator<int>>(50)));
        v.rresize(200, 1);
        assert(v.size() == 200);
        assert(v.capacity() >= 200);
        for (unsigned i = 0; i < 50; ++i)
            assert(v[v.size() - 1 - i] == 0);
        for (unsigned i = 50; i < 200; ++i)
            assert(v[v.size() - 1 - i] == 1);
    }
    {
        bv::bidirectional_vector<int, safe_allocator<int>> v(100);
        v.rresize(50, 1);
        assert(v.size() == 50);
        assert(v.capacity() == 100);
        v.rresize(200, 1);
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
