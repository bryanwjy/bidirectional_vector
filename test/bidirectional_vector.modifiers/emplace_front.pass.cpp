// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// template <class... Args> reference emplace_front(Args&&... args);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cassert>

class A {
    int i_;
    double d_;

public:
    A(A const&) = delete;
    A& operator=(A const&) = delete;

    constexpr A(int i, double d) : i_(i), d_(d) {}

    constexpr A(A&& a) : i_(a.i_), d_(a.d_) {
        a.i_ = 0;
        a.d_ = 0;
    }

    constexpr A& operator=(A&& a) {
        i_ = a.i_;
        d_ = a.d_;
        a.i_ = 0;
        a.d_ = 0;
        return *this;
    }

    constexpr int geti() const { return i_; }
    constexpr double getd() const { return d_; }
};

constexpr bool tests() {
    {
        bv::bidirectional_vector<A> c;
        A& r1 = c.emplace_front(2, 3.5);
        assert(c.size() == 1);
        assert(&r1 == &c.front());
        assert(c.back().geti() == 2);
        assert(c.back().getd() == 3.5);
        A& r2 = c.emplace_front(3, 4.5);
        assert(c.size() == 2);
        assert(&r2 == &c.front());
        assert(c.back().geti() == 2);
        assert(c.back().getd() == 3.5);
        assert(c.front().geti() == 3);
        assert(c.front().getd() == 4.5);
    }
    {
        bv::bidirectional_vector<A, limited_allocator<A, 4>> c;
        A& r1 = c.emplace_front(2, 3.5);
        assert(c.size() == 1);
        assert(&r1 == &c.front());
        assert(c.back().geti() == 2);
        assert(c.back().getd() == 3.5);
        A& r2 = c.emplace_front(3, 4.5);
        assert(c.size() == 2);
        assert(&r2 == &c.front());
        assert(c.back().geti() == 2);
        assert(c.back().getd() == 3.5);
        assert(c.front().geti() == 3);
        assert(c.front().getd() == 4.5);
    }
    {
        bv::bidirectional_vector<A, min_allocator<A>> c;
        A& r1 = c.emplace_front(2, 3.5);
        assert(c.size() == 1);
        assert(&r1 == &c.front());
        assert(c.back().geti() == 2);
        assert(c.back().getd() == 3.5);
        A& r2 = c.emplace_front(3, 4.5);
        assert(c.size() == 2);
        assert(&r2 == &c.front());
        assert(c.back().geti() == 2);
        assert(c.back().getd() == 3.5);
        assert(c.front().geti() == 3);
        assert(c.front().getd() == 4.5);
    }
    {
        bv::bidirectional_vector<A, safe_allocator<A>> c;
        A& r1 = c.emplace_front(2, 3.5);
        assert(c.size() == 1);
        assert(&r1 == &c.front());
        assert(c.back().geti() == 2);
        assert(c.back().getd() == 3.5);
        A& r2 = c.emplace_front(3, 4.5);
        assert(c.size() == 2);
        assert(&r2 == &c.front());
        assert(c.back().geti() == 2);
        assert(c.back().getd() == 3.5);
        assert(c.front().geti() == 3);
        assert(c.front().getd() == 4.5);
    }
    {
        bv::bidirectional_vector<Tag_X, TaggingAllocator<Tag_X>> c;
        c.emplace_back();
        assert(c.size() == 1);
        c.emplace_front(1, 2, 3);
        assert(c.size() == 2);
    }

    { // LWG 2164
        int arr[] = {4, 3, 2, 1, 0};
        int sz = 5;
        bv::bidirectional_vector<int> c(arr, arr + sz);
        while (c.size() < c.capacity())
            c.push_front(sz++);
        c.emplace_front(c.back());
        assert(c.front() == 0);
        for (int i = 0; i < sz; ++i)
            assert(c[-1 - i] == i);
    }
    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());

    return 0;
}
