// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// bidirectional_vector(const bidirectional_vector& v, const allocator_type& a);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cassert>

template <class C>
constexpr void test(C const& x, typename C::allocator_type const& a) {
    typename C::size_type s = x.size();
    C c(x, a);
    assert(c.size() == s);
    assert(c == x);
}

constexpr bool tests() {
    {
        int a[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 8, 7, 6, 5, 4, 3, 1, 0};
        int* an = a + sizeof(a) / sizeof(a[0]);
        test(bv::bidirectional_vector<int>(a, an), std::allocator<int>());
    }
    {
        bv::bidirectional_vector<int, test_allocator<int>> l(
            3, 2, test_allocator<int>(5));
        bv::bidirectional_vector<int, test_allocator<int>> l2(
            l, test_allocator<int>(3));
        assert(l2 == l);
        assert(l2.get_allocator() == test_allocator<int>(3));
    }
    {
        bv::bidirectional_vector<int, other_allocator<int>> l(
            3, 2, other_allocator<int>(5));
        bv::bidirectional_vector<int, other_allocator<int>> l2(
            l, other_allocator<int>(3));
        assert(l2 == l);
        assert(l2.get_allocator() == other_allocator<int>(3));
    }
    {
        // Test copy ctor with allocator and empty source
        bv::bidirectional_vector<int, other_allocator<int>> l(
            other_allocator<int>(5));
        bv::bidirectional_vector<int, other_allocator<int>> l2(
            l, other_allocator<int>(3));
        assert(l2 == l);
        assert(l2.get_allocator() == other_allocator<int>(3));
        assert(l2.empty());
    }
    {
        int a[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 8, 7, 6, 5, 4, 3, 1, 0};
        int* an = a + sizeof(a) / sizeof(a[0]);
        test(bv::bidirectional_vector<int, min_allocator<int>>(a, an),
            min_allocator<int>());
        test(bv::bidirectional_vector<int, safe_allocator<int>>(a, an),
            safe_allocator<int>());
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> l(
            3, 2, min_allocator<int>());
        bv::bidirectional_vector<int, min_allocator<int>> l2(
            l, min_allocator<int>());
        assert(l2 == l);
        assert(l2.get_allocator() == min_allocator<int>());
    }
    {
        bv::bidirectional_vector<int, safe_allocator<int>> l(
            3, 2, safe_allocator<int>());
        bv::bidirectional_vector<int, safe_allocator<int>> l2(
            l, safe_allocator<int>());
        assert(l2 == l);
        assert(l2.get_allocator() == safe_allocator<int>());
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
