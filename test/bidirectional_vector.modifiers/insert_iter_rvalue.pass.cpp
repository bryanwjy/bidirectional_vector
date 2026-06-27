// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// iterator insert(const_iterator position, value_type&& x);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "moveonly.h"
#include "test_allocator.h"

#include <cassert>

constexpr bool tests() {
    {
        bv::bidirectional_vector<MoveOnly> v(100);
        bv::bidirectional_vector<MoveOnly>::iterator i =
            v.insert(v.cbegin() + 10, MoveOnly(3));
        assert(v.size() == 101);
        assert(i == v.begin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[j] == MoveOnly());
        assert(v[j] == MoveOnly(3));
        for (++j; j < 101; ++j)
            assert(v[j] == MoveOnly());
    }
    {
        bv::bidirectional_vector<MoveOnly, limited_allocator<MoveOnly, 300>> v(
            100);
        bv::bidirectional_vector<MoveOnly,
            limited_allocator<MoveOnly, 300>>::iterator i =
            v.insert(v.cbegin() + 10, MoveOnly(3));
        assert(v.size() == 101);
        assert(i == v.begin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[j] == MoveOnly());
        assert(v[j] == MoveOnly(3));
        for (++j; j < 101; ++j)
            assert(v[j] == MoveOnly());
    }
    {
        bv::bidirectional_vector<MoveOnly, min_allocator<MoveOnly>> v(100);
        bv::bidirectional_vector<MoveOnly, min_allocator<MoveOnly>>::iterator
            i = v.insert(v.cbegin() + 10, MoveOnly(3));
        assert(v.size() == 101);
        assert(i == v.begin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[j] == MoveOnly());
        assert(v[j] == MoveOnly(3));
        for (++j; j < 101; ++j)
            assert(v[j] == MoveOnly());
    }
    {
        bv::bidirectional_vector<MoveOnly, safe_allocator<MoveOnly>> v(100);
        bv::bidirectional_vector<MoveOnly, safe_allocator<MoveOnly>>::iterator
            i = v.insert(v.cbegin() + 10, MoveOnly(3));
        assert(v.size() == 101);
        assert(i == v.begin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[j] == MoveOnly());
        assert(v[j] == MoveOnly(3));
        for (++j; j < 101; ++j)
            assert(v[j] == MoveOnly());
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
