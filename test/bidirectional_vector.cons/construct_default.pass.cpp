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

// vector();
// vector(const Alloc&);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "not_constructible.h"
#include "test_allocator.h"

#include <cassert>

template <class C>
constexpr void test0() {
    static_assert((noexcept(C{})), "");
    C c;
    assert(c.empty());
    assert(c.get_allocator() == typename C::allocator_type());
    C c1 = {};

    assert(c1.empty());
    assert(c1.get_allocator() == typename C::allocator_type());
}

template <class C>
constexpr void test1(typename C::allocator_type const& a) {
    static_assert((noexcept(C{typename C::allocator_type{}})), "");
    C c(a);
    assert(c.empty());
    assert(c.get_allocator() == a);
}

constexpr bool tests() {
    {
        test0<bv::bidirectional_vector<int>>();
        test0<bv::bidirectional_vector<NotConstructible>>();
        test1<bv::bidirectional_vector<int, test_allocator<int>>>(
            test_allocator<int>(3));
        test1<bv::bidirectional_vector<NotConstructible,
            test_allocator<NotConstructible>>>(
            test_allocator<NotConstructible>(5));
    }
    {
        bv::bidirectional_vector<int, limited_allocator<int, 10>> v;
        assert(v.empty());
    }
    {
        test0<bv::bidirectional_vector<int, min_allocator<int>>>();
        test0<bv::bidirectional_vector<NotConstructible,
            min_allocator<NotConstructible>>>();
        test1<bv::bidirectional_vector<int, min_allocator<int>>>(
            min_allocator<int>{});
        test1<bv::bidirectional_vector<NotConstructible,
            min_allocator<NotConstructible>>>(
            min_allocator<NotConstructible>{});
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> v;
        assert(v.empty());
    }

    {
        test0<bv::bidirectional_vector<int, explicit_allocator<int>>>();
        test0<bv::bidirectional_vector<NotConstructible,
            explicit_allocator<NotConstructible>>>();
        test1<bv::bidirectional_vector<int, explicit_allocator<int>>>(
            explicit_allocator<int>{});
        test1<bv::bidirectional_vector<NotConstructible,
            explicit_allocator<NotConstructible>>>(
            explicit_allocator<NotConstructible>{});
    }
    {
        bv::bidirectional_vector<int, explicit_allocator<int>> v;
        assert(v.empty());
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
