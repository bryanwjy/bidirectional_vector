// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// ~bidirectional_vector() // implied noexcept;

#include "bidirectional_vector.hpp"
#include "moveonly.h"
#include "test_allocator.h"

#include <cassert>

template <class T>
struct some_alloc {
    typedef T value_type;
    some_alloc(some_alloc const&);
    ~some_alloc() noexcept(false);
    void allocate(std::size_t);
};

constexpr bool tests() {
    {
        typedef bv::bidirectional_vector<MoveOnly> C;
        static_assert(std::is_nothrow_destructible<C>::value, "");
    }
    {
        typedef bv::bidirectional_vector<MoveOnly, test_allocator<MoveOnly>> C;
        static_assert(std::is_nothrow_destructible<C>::value, "");
    }
    {
        typedef bv::bidirectional_vector<MoveOnly, other_allocator<MoveOnly>> C;
        static_assert(std::is_nothrow_destructible<C>::value, "");
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
