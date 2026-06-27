// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// iterator insert(const_iterator p, initializer_list<value_type> il);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"

#include <cassert>

int throw_if_zero = 2;
int constructed_count = 0;

struct ThrowSometimes {
    ThrowSometimes() { ++constructed_count; }
    ThrowSometimes(ThrowSometimes const&) {
        if (--throw_if_zero == 0)
            throw 1;
        ++constructed_count;
    }
    ThrowSometimes& operator=(ThrowSometimes const&) {
        if (--throw_if_zero == 0)
            throw 1;
        ++constructed_count;
        return *this;
    }
    ~ThrowSometimes() { --constructed_count; }
};

void test_throwing() {
    bv::bidirectional_vector<ThrowSometimes> v;
    v.reserve(4);
    v.emplace_front();
    v.emplace_front();
    try {
        v.insert(v.rend(), {ThrowSometimes{}, ThrowSometimes{}});
        assert(false);
    } catch (int) {
        assert(v.size() == 2);
        assert(constructed_count == 2);
    }
}

constexpr bool tests() {
    {
        bv::bidirectional_vector<int> d(10, 1);
        bv::bidirectional_vector<int>::reverse_iterator i =
            d.insert(d.crbegin() + 2, {3, 4, 5, 6});
        assert(d.size() == 14);
        assert(i == d.rbegin() + 2);
        assert(d[0] == 1);
        assert(d[1] == 1);
        assert(d[2] == 1);
        assert(d[3] == 1);
        assert(d[4] == 1);
        assert(d[5] == 1);
        assert(d[6] == 1);
        assert(d[7] == 1);
        assert(d[8] == 3);
        assert(d[9] == 4);
        assert(d[10] == 5);
        assert(d[11] == 6);
        assert(d[12] == 1);
        assert(d[13] == 1);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> d(10, 1);
        bv::bidirectional_vector<int, min_allocator<int>>::reverse_iterator i =
            d.insert(d.crbegin() + 2, {3, 4, 5, 6});
        assert(d.size() == 14);
        assert(i == d.rbegin() + 2);
        assert(d[0] == 1);
        assert(d[1] == 1);
        assert(d[2] == 1);
        assert(d[3] == 1);
        assert(d[4] == 1);
        assert(d[5] == 1);
        assert(d[6] == 1);
        assert(d[7] == 1);
        assert(d[8] == 3);
        assert(d[9] == 4);
        assert(d[10] == 5);
        assert(d[11] == 6);
        assert(d[12] == 1);
        assert(d[13] == 1);
    }

    return true;
}

int main(int, char**) {
    test_throwing();
    tests();
    static_assert(tests());
    return 0;
}
