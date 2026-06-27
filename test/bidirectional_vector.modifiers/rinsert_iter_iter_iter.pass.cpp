// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// template <class Iter>
//   iterator insert(const_iterator position, Iter first, Iter last);

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"
#include "test_iterators.h"

#include <cassert>
#include <cstddef>

namespace adl {
struct S {};
void make_move_iterator(S*) {}
} // namespace adl

constexpr bool tests() {
    //
    // Tests for input_iterator
    // Vector may or may not reallocate during insertion -- test both cases.
    //
    { // Test insertion into a vector with less spare space available than the
      // input range, triggering reallocation
        typedef bv::bidirectional_vector<int> V;
        V v(100);
        int a[] = {1, 2, 3, 4, 5};
        int const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, cpp17_input_iterator<int const*>(a),
                cpp17_input_iterator<int const*>(a + N));
        assert(v.size() == 100 + N);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < 105; ++j)
            assert(v[-1 - j] == 0);
    }
    { // Test insertion into a vector with sufficient spare space where no
      // reallocation happens
        typedef bv::bidirectional_vector<int> V;
        V v(100);
        v.reserve(v.size() + 10);
        int a[] = {1, 2, 3, 4, 5};
        int const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, cpp17_input_iterator<int const*>(a),
                cpp17_input_iterator<int const*>(a + N));
        assert(v.size() == 100 + N);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < 105; ++j)
            assert(v[-1 - j] == 0);
    }

    //
    // Tests for forward_iterator
    //
    {
        typedef bv::bidirectional_vector<int> V;
        V v(100);
        int a[] = {1, 2, 3, 4, 5};
        int const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, forward_iterator<int const*>(a),
                forward_iterator<int const*>(a + N));
        assert(v.size() == 100 + N);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < 105; ++j)
            assert(v[-1 - j] == 0);
    }
    {
        typedef bv::bidirectional_vector<int> V;
        V v(100);
        while (v.size() < v.capacity())
            v.push_back(0); // force reallocation
        std::size_t sz = v.size();
        int a[] = {1, 2, 3, 4, 5};
        unsigned const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, forward_iterator<int const*>(a),
                forward_iterator<int const*>(a + N));
        assert(v.size() == sz + N);
        assert(i == v.rbegin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < v.size(); ++j)
            assert(v[-1 - j] == 0);
    }
    {
        typedef bv::bidirectional_vector<int> V;
        V v(100);
        v.reserve(128); // force no reallocation
        std::size_t sz = v.size();
        int a[] = {1, 2, 3, 4, 5};
        unsigned const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, forward_iterator<int const*>(a),
                forward_iterator<int const*>(a + N));
        assert(v.size() == sz + N);
        assert(i == v.rbegin() + 10);
        std::size_t j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < v.size(); ++j)
            assert(v[-1 - j] == 0);
    }
    {
        typedef bv::bidirectional_vector<int, limited_allocator<int, 308>> V;
        V v(100);
        int a[] = {1, 2, 3, 4, 5};
        int const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, cpp17_input_iterator<int const*>(a),
                cpp17_input_iterator<int const*>(a + N));
        assert(v.size() == 100 + N);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < 105; ++j)
            assert(v[-1 - j] == 0);
    }
    {
        typedef bv::bidirectional_vector<int, limited_allocator<int, 300>> V;
        V v(100);
        int a[] = {1, 2, 3, 4, 5};
        int const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, forward_iterator<int const*>(a),
                forward_iterator<int const*>(a + N));
        assert(v.size() == 100 + N);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < 105; ++j)
            assert(v[-1 - j] == 0);
    }
    { // Ensure that iterator-pair insert() doesn't use unexpected assignment.
        struct Wrapper {
            constexpr Wrapper(int n) : n_(n) {}

            int n_;

        private:
            void operator=(int);
        };

        int a[] = {1, 2, 3, 4, 5};
        std::size_t const count = sizeof(a) / sizeof(a[0]);
        bv::bidirectional_vector<Wrapper> v;
        v.insert(v.rend(), a, a + count);
        assert(v.size() == count);
        for (std::size_t i = 0; i != count; ++i)
            assert(v[i].n_ == a[i]);
    }
    {
        typedef bv::bidirectional_vector<int, min_allocator<int>> V;
        V v(100);
        int a[] = {1, 2, 3, 4, 5};
        int const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, cpp17_input_iterator<int const*>(a),
                cpp17_input_iterator<int const*>(a + N));
        assert(v.size() == 100 + N);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < 105; ++j)
            assert(v[-1 - j] == 0);
    }
    {
        typedef bv::bidirectional_vector<int, min_allocator<int>> V;
        V v(100);
        int a[] = {1, 2, 3, 4, 5};
        int const N = sizeof(a) / sizeof(a[0]);
        V::reverse_iterator i =
            v.insert(v.crbegin() + 10, forward_iterator<int const*>(a),
                forward_iterator<int const*>(a + N));
        assert(v.size() == 100 + N);
        assert(i == v.rbegin() + 10);
        int j;
        for (j = 0; j < 10; ++j)
            assert(v[-1 - j] == 0);
        for (std::size_t k = 0; k < N; ++j, ++k)
            assert(v[-1 - j] == a[N - k - 1]);
        for (; j < 105; ++j)
            assert(v[-1 - j] == 0);
    }

    {
        bv::bidirectional_vector<adl::S> s;
        s.insert(s.rend(), cpp17_input_iterator<adl::S*>(nullptr),
            cpp17_input_iterator<adl::S*>(nullptr));
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
