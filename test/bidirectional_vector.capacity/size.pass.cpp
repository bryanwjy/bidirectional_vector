// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// size_type size() const noexcept;

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "static_asserts.h"

#include <cassert>

constexpr bool tests() {
    {
        typedef bv::bidirectional_vector<int> C;
        C c;
        ASSERT_NOEXCEPT(c.size());
        assert(c.size() == 0);
        c.push_back(C::value_type(2));
        assert(c.size() == 1);
        c.push_back(C::value_type(1));
        assert(c.size() == 2);
        c.push_back(C::value_type(3));
        assert(c.size() == 3);
        c.erase(c.begin());
        assert(c.size() == 2);
        c.erase(c.begin());
        assert(c.size() == 1);
        c.erase(c.begin());
        assert(c.size() == 0);
    }
    {
        typedef bv::bidirectional_vector<int, min_allocator<int>> C;
        C c;
        ASSERT_NOEXCEPT(c.size());
        assert(c.size() == 0);
        c.push_back(C::value_type(2));
        assert(c.size() == 1);
        c.push_back(C::value_type(1));
        assert(c.size() == 2);
        c.push_back(C::value_type(3));
        assert(c.size() == 3);
        c.erase(c.begin());
        assert(c.size() == 2);
        c.erase(c.begin());
        assert(c.size() == 1);
        c.erase(c.begin());
        assert(c.size() == 0);
    }
    {
        typedef bv::bidirectional_vector<int, safe_allocator<int>> C;
        C c;
        ASSERT_NOEXCEPT(c.size());
        assert(c.size() == 0);
        c.push_back(C::value_type(2));
        assert(c.size() == 1);
        c.push_back(C::value_type(1));
        assert(c.size() == 2);
        c.push_back(C::value_type(3));
        assert(c.size() == 3);
        c.erase(c.begin());
        assert(c.size() == 2);
        c.erase(c.begin());
        assert(c.size() == 1);
        c.erase(c.begin());
        assert(c.size() == 0);
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
