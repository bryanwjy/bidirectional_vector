// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// iterator insert(const_iterator position, const value_type& x);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cassert>
#include <cstddef>

constexpr bool test() {
    {
        bv::bidirectional_vector<int> v(100);
        int const lvalue = 1;
        bv::bidirectional_vector<int>::reverse_iterator i =
            v.insert(v.crbegin() + 10, lvalue);
        assert(v.size() == 101);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        assert(v[-1 - j] == 1);
        for (++j; j < 101; ++j)
            assert(v[-1 - j] == 0);
    }
    {
        std::size_t const n = 100;
        bv::bidirectional_vector<int> v(n);
        v.reserve(n + 1);
        int const lvalue = 1;

        // no reallocation expected
        bv::bidirectional_vector<int>::reverse_iterator it =
            v.insert(v.crbegin() + n, lvalue);

        assert(v.size() == n + 1);
        assert(it == v.rbegin() + n);
        for (std::size_t i = 0; i < n; ++i) {
            assert(v[-1 - i] == 0);
        }
        assert(v[-1 - n] == lvalue);
    }
    {
        bv::bidirectional_vector<int> v(100);
        while (v.size() < v.capacity())
            v.push_back(0); // force reallocation
        std::size_t sz = v.size();
        int const lvalue = 1;
        bv::bidirectional_vector<int>::reverse_iterator i =
            v.insert(v.crbegin() + 10, lvalue);
        assert(v.size() == sz + 1);
        assert(i == v.rbegin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        assert(v[-1 - j] == 1);
        for (++j; j < v.size(); ++j)
            assert(v[-1 - j] == 0);
    }
    {
        bv::bidirectional_vector<int> v(100);
        while (v.size() < v.capacity())
            v.push_back(0);
        v.pop_back();
        v.pop_back(); // force no reallocation
        std::size_t sz = v.size();
        int const lvalue = 1;
        bv::bidirectional_vector<int>::reverse_iterator i =
            v.insert(v.crbegin() + 10, lvalue);
        assert(v.size() == sz + 1);
        assert(i == v.rbegin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        assert(v[-1 - j] == 1);
        for (++j; j < v.size(); ++j)
            assert(v[-1 - j] == 0);
    }
    {
        bv::bidirectional_vector<int, limited_allocator<int, 300>> v(100);
        int const lvalue = 1;
        bv::bidirectional_vector<int,
            limited_allocator<int, 300>>::reverse_iterator i =
            v.insert(v.crbegin() + 10, lvalue);
        assert(v.size() == 101);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        assert(v[-1 - j] == 1);
        for (++j; j < 101; ++j)
            assert(v[-1 - j] == 0);
    }
    {
        bv::bidirectional_vector<int, min_allocator<int>> v(100);
        int const lvalue = 1;
        bv::bidirectional_vector<int, min_allocator<int>>::reverse_iterator i =
            v.insert(v.crbegin() + 10, lvalue);
        assert(v.size() == 101);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        assert(v[-1 - j] == 1);
        for (++j; j < 101; ++j)
            assert(v[-1 - j] == 0);
    }
    {
        bv::bidirectional_vector<int, safe_allocator<int>> v(100);
        int const lvalue = 1;
        bv::bidirectional_vector<int, safe_allocator<int>>::reverse_iterator i =
            v.insert(v.crbegin() + 10, lvalue);
        assert(v.size() == 101);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        assert(v[-1 - j] == 1);
        for (++j; j < 101; ++j)
            assert(v[-1 - j] == 0);
    }

    return true;
}

int main(int, char**) {
    test();
    static_assert(test());

    return 0;
}
