// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// reverse_iterator       rbegin();
// reverse_iterator       rend();
// const_reverse_iterator rbegin()  const;
// const_reverse_iterator rend()    const;
// const_reverse_iterator crbegin() const;
// const_reverse_iterator crend()   const;

#include "bidirectional_vector.hpp"
#include "min_allocator.h"

#include <cassert>
#include <iterator>

template <class Vector>
constexpr void check_vector_reverse_iterators() {
    {
        Vector vec;
        assert(vec.rbegin() == vec.rend());
        assert(vec.crbegin() == vec.crend());
    }
    {
        int const n = 10;
        Vector vec;
        Vector const& cvec = vec;
        vec.reserve(n);
        for (int i = 0; i < n; ++i)
            vec.push_back(i);
        {
            int iterations = 0;

            for (typename Vector::const_reverse_iterator it = vec.crbegin();
                it != vec.crend(); ++it) {
                assert(*it == (n - iterations - 1));
                ++iterations;
            }
            assert(iterations == n);
        }
        {
            assert(cvec.rbegin() == vec.crbegin());
            assert(cvec.rend() == vec.crend());
        }
        {
            int iterations = 0;

            for (typename Vector::reverse_iterator it = vec.rbegin();
                it != vec.rend(); ++it) {
                assert(*it == (n - iterations - 1));
                *it = 40;
                assert(*it == 40);
                ++iterations;
            }
            assert(iterations == n);
        }

        assert(std::distance(vec.rbegin(), vec.rend()) == n);
        assert(std::distance(cvec.rbegin(), cvec.rend()) == n);
        assert(std::distance(vec.crbegin(), vec.crend()) == n);
        assert(std::distance(cvec.crbegin(), cvec.crend()) == n);
    }
}

constexpr bool test() {
    check_vector_reverse_iterators<bv::bidirectional_vector<int>>();
    check_vector_reverse_iterators<
        bv::bidirectional_vector<int, min_allocator<int>>>();

    return true;
}

int main(int, char**) {
    test();
    static_assert(test());

    return 0;
}
