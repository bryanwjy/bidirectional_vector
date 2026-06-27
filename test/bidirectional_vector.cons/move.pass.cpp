// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// bidirectional_vector(bidirectional_vector&& c);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "moveonly.h"
#include "test_allocator.h"

#include <cassert>

constexpr bool tests() {
    test_allocator_statistics alloc_stats;
    {
        bv::bidirectional_vector<MoveOnly, test_allocator<MoveOnly>> l(
            test_allocator<MoveOnly>(5, &alloc_stats));
        bv::bidirectional_vector<MoveOnly, test_allocator<MoveOnly>> lo(
            test_allocator<MoveOnly>(5, &alloc_stats));
        for (int i = 1; i <= 3; ++i) {
            l.push_back(i);
            lo.push_back(i);
        }
        bv::bidirectional_vector<MoveOnly, test_allocator<MoveOnly>> l2 =
            std::move(l);
        assert(l2 == lo);
        assert(l.empty());
        assert(l2.get_allocator() == lo.get_allocator());
    }
    {
        bv::bidirectional_vector<MoveOnly, other_allocator<MoveOnly>> l(
            other_allocator<MoveOnly>(5));
        bv::bidirectional_vector<MoveOnly, other_allocator<MoveOnly>> lo(
            other_allocator<MoveOnly>(5));
        for (int i = 1; i <= 3; ++i) {
            l.push_back(i);
            lo.push_back(i);
        }
        bv::bidirectional_vector<MoveOnly, other_allocator<MoveOnly>> l2 =
            std::move(l);
        assert(l2 == lo);
        assert(l.empty());
        assert(l2.get_allocator() == lo.get_allocator());
    }
    {
        int a1[] = {1, 3, 7, 9, 10};
        bv::bidirectional_vector<int> c1(a1, a1 + sizeof(a1) / sizeof(a1[0]));
        bv::bidirectional_vector<int>::const_iterator i = c1.begin();
        bv::bidirectional_vector<int> c2 = std::move(c1);
        bv::bidirectional_vector<int>::iterator j = c2.erase(i);
        assert(*j == 3);
    }
    {
        int a1[] = {1, 3, 7, 9, 10};
        bv::bidirectional_vector<int> c1(a1, a1 + sizeof(a1) / sizeof(a1[0]));
        bv::bidirectional_vector<int>::const_reverse_iterator i = c1.rbegin();
        bv::bidirectional_vector<int> c2 = std::move(c1);
        bv::bidirectional_vector<int>::reverse_iterator j = c2.erase(i);
        assert(*j == 9);
    }
    {
        bv::bidirectional_vector<MoveOnly, min_allocator<MoveOnly>> l(
            (min_allocator<MoveOnly>()));
        bv::bidirectional_vector<MoveOnly, min_allocator<MoveOnly>> lo(
            (min_allocator<MoveOnly>()));
        for (int i = 1; i <= 3; ++i) {
            l.push_back(i);
            lo.push_back(i);
        }
        bv::bidirectional_vector<MoveOnly, min_allocator<MoveOnly>> l2 =
            std::move(l);
        assert(l2 == lo);
        assert(l.empty());
        assert(l2.get_allocator() == lo.get_allocator());
    }
    {
        int a1[] = {1, 3, 7, 9, 10};
        bv::bidirectional_vector<int, min_allocator<int>> c1(
            a1, a1 + sizeof(a1) / sizeof(a1[0]));
        bv::bidirectional_vector<int, min_allocator<int>>::const_iterator i =
            c1.begin();
        bv::bidirectional_vector<int, min_allocator<int>> c2 = std::move(c1);
        bv::bidirectional_vector<int, min_allocator<int>>::iterator j =
            c2.erase(i);
        assert(*j == 3);
    }
    {
        int a1[] = {1, 3, 7, 9, 10};
        bv::bidirectional_vector<int, min_allocator<int>> c1(
            a1, a1 + sizeof(a1) / sizeof(a1[0]));
        bv::bidirectional_vector<int,
            min_allocator<int>>::const_reverse_iterator i = c1.rbegin();
        bv::bidirectional_vector<int, min_allocator<int>> c2 = std::move(c1);
        bv::bidirectional_vector<int, min_allocator<int>>::reverse_iterator j =
            c2.erase(i);
        assert(*j == 9);
    }
    {
        bv::bidirectional_vector<MoveOnly, safe_allocator<MoveOnly>> l(
            (safe_allocator<MoveOnly>()));
        bv::bidirectional_vector<MoveOnly, safe_allocator<MoveOnly>> lo(
            (safe_allocator<MoveOnly>()));
        for (int i = 1; i <= 3; ++i) {
            l.push_back(i);
            lo.push_back(i);
        }
        bv::bidirectional_vector<MoveOnly, safe_allocator<MoveOnly>> l2 =
            std::move(l);
        assert(l2 == lo);
        assert(l.empty());
        assert(l2.get_allocator() == lo.get_allocator());
    }
    {
        int a1[] = {1, 3, 7, 9, 10};
        bv::bidirectional_vector<int, safe_allocator<int>> c1(
            a1, a1 + sizeof(a1) / sizeof(a1[0]));
        bv::bidirectional_vector<int, safe_allocator<int>>::const_iterator i =
            c1.begin();
        bv::bidirectional_vector<int, safe_allocator<int>> c2 = std::move(c1);
        bv::bidirectional_vector<int, safe_allocator<int>>::iterator j =
            c2.erase(i);
        assert(*j == 3);
    }
    {
        int a1[] = {1, 3, 7, 9, 10};
        bv::bidirectional_vector<int, safe_allocator<int>> c1(
            a1, a1 + sizeof(a1) / sizeof(a1[0]));
        bv::bidirectional_vector<int,
            safe_allocator<int>>::const_reverse_iterator i = c1.rbegin();
        bv::bidirectional_vector<int, safe_allocator<int>> c2 = std::move(c1);
        bv::bidirectional_vector<int, safe_allocator<int>>::reverse_iterator j =
            c2.erase(i);
        assert(*j == 9);
    }
    {
        alloc_stats.clear();
        using Vect = bv::bidirectional_vector<int, test_allocator<int>>;
        Vect v(test_allocator<int>(42, 101, &alloc_stats));
        assert(alloc_stats.count == 1);
        assert(alloc_stats.copied == 1);
        assert(alloc_stats.moved == 0);
        {
            test_allocator<int> const& a = v.get_allocator();
            assert(a.get_data() == 42);
            assert(a.get_id() == 101);
        }
        assert(alloc_stats.count == 1);
        alloc_stats.clear_ctor_counters();

        Vect v2 = std::move(v);
        assert(alloc_stats.count == 2);
        assert(alloc_stats.copied == 0);
        assert(alloc_stats.moved == 1);
        {
            test_allocator<int> const& a1 = v.get_allocator();
            assert(a1.get_id() == test_alloc_base::moved_value);
            assert(a1.get_data() == 42);

            test_allocator<int> const& a2 = v2.get_allocator();
            assert(a2.get_id() == 101);
            assert(a2.get_data() == 42);

            assert(a1 == a2);
        }
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
