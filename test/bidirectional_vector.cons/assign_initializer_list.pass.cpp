// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// void assign(initializer_list<value_type> il);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"

#include <cassert>

template <typename Vec>
constexpr void test(Vec& v) {
    v.assign({3, 4, 5, 6});
    assert(v.size() == 4);
    assert(v[0] == 3);
    assert(v[1] == 4);
    assert(v[2] == 5);
    assert(v[3] == 6);
}

constexpr bool tests() {
    {
        typedef bv::bidirectional_vector<int> V;
        V d1;
        V d2;
        d2.reserve(10); // no reallocation during assign.
        test(d1);
        test(d2);
    }
    {
        typedef bv::bidirectional_vector<int, min_allocator<int>> V;
        V d1;
        V d2;
        d2.reserve(10); // no reallocation during assign.
        test(d1);
        test(d2);
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
