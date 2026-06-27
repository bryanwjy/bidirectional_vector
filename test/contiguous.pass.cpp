// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cassert>

template <class C>
constexpr void test_contiguous(C const& c) {
    if (c.ccontiguous_split() == c.cbegin()) {
        return;
    }

    for (auto const idx : std::views::iota(
             0, std::ranges::distance(c.cbegin(), c.ccontiguous_split())))
        assert(*(c.begin() + idx) == *(std::addressof(*c.begin()) + idx));

    if (c.ccontiguous_split() == c.cend()) {
        return;
    }

    auto const to_contiguous_split =
        std::ranges::distance(c.cbegin(), c.ccontiguous_split());
    for (auto const idx :
        std::views::iota(to_contiguous_split, std::ranges::distance(c)))
        assert(*(c.cbegin() + idx) ==
            *(std::addressof(*(c.cbegin() + to_contiguous_split)) +
                (idx - to_contiguous_split)));
}

constexpr bool tests() {
    {
        typedef int T;
        typedef bv::bidirectional_vector<T> C;
        test_contiguous(C());
        test_contiguous(C(3, 5));
    }

    {
        typedef double T;
        typedef test_allocator<T> A;
        typedef bv::bidirectional_vector<T, A> C;
        test_contiguous(C(A(3)));
        test_contiguous(C(7, 9.0, A(5)));
    }
    {
        typedef double T;
        typedef min_allocator<T> A;
        typedef bv::bidirectional_vector<T, A> C;
        test_contiguous(C(A{}));
        test_contiguous(C(9, 11.0, A{}));
    }
    {
        typedef double T;
        typedef safe_allocator<T> A;
        typedef bv::bidirectional_vector<T, A> C;
        test_contiguous(C(A{}));
        test_contiguous(C(9, 11.0, A{}));
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());

    return 0;
}
