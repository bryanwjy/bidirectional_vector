// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// <bidirectional_vector.hpp>

//       reference operator[](difference_type __i);
// const_reference operator[](difference_type __i) const;
//
//       reference at(difference_type __i);
// const_reference at(difference_type __i) const;
//
//       reference front();
// const_reference front() const;
//
//       reference back();
// const_reference back() const;

#include "bidirectional_vector.hpp"
#include "min_allocator.h"

#include <cassert>
#include <stdexcept>
#include <type_traits>

static constexpr struct ignored_t {
    constexpr void operator=(auto const&) const noexcept {}
} ignored;

template <class C>
constexpr C make(int size, int start) {
    C c;
    for (int i = 0; i < size; ++i)
        c.push_back(start + i);
    return c;
}

template <class Vector>
constexpr void test_get_basic(Vector& c, int start_value) {
    int const n = static_cast<int>(c.size());
    for (int i = 0; i < n; ++i)
        assert(c[i] == start_value + i);
    for (int i = 0; i < n; ++i)
        assert(c.at(i) == start_value + i);

    for (int i = 1; i < n; ++i)
        assert(c[-i] == start_value + n - i);

    for (int i = 0; i < n; ++i)
        assert(c.at(i) == start_value + i);

    for (int i = 1; i < n; ++i)
        assert(c.at(-i) == start_value + n - i);

    if (!std::is_constant_evaluated()) {
        try {
            ignored = c.at(n);
            assert(false);
        } catch (std::out_of_range const&) {}

        try {
            ignored = c.at(-n - 1);
            assert(false);
        } catch (std::out_of_range const&) {}
    }

    assert(c.front() == start_value);
    assert(c.back() == start_value + n - 1);
}

template <class Vector>
constexpr void test_get() {
    int start_value = 35;
    Vector c = make<Vector>(10, start_value);
    assert(c.size() == 10);
    Vector const& cc = c;
    test_get_basic(c, start_value);
    test_get_basic(cc, start_value);
}

template <class Vector>
constexpr void test_set() {
    int start_value = 35;
    int const n = 10;
    Vector c = make<Vector>(n, start_value);

    for (int i = 0; i < n; ++i) {
        assert(c[i] == start_value + i);
        c[i] = start_value + i + 1;
        assert(c[i] == start_value + i + 1);
    }
    for (int i = 0; i < n; ++i) {
        assert(c.at(i) == start_value + i + 1);
        c.at(i) = start_value + i + 2;
        assert(c.at(i) == start_value + i + 2);
    }

    assert(c.front() == start_value + 2);
    c.front() = start_value + 3;
    assert(c.front() == start_value + 3);

    assert(c.back() == start_value + n + 1);
    c.back() = start_value + n + 2;
    assert(c.back() == start_value + n + 2);
}

template <class Vector>
constexpr void test_rset() {
    int start_value = 35;
    int const n = 10;
    Vector c = make<Vector>(n, start_value);

    for (int i = 1; i <= n; ++i) {
        assert(c[-i] == start_value + n - i);
        c[-i] = start_value + n - i + 1;
        assert(c[-i] == start_value + n - i + 1);
    }
    for (int i = 1; i <= n; ++i) {
        assert(c.at(-i) == start_value + n - i + 1);
        c.at(-i) = start_value + n - i + 2;
        assert(c.at(-i) == start_value + n - i + 2);
    }
}

template <class Vector>
constexpr void test() {
    test_get<Vector>();
    test_set<Vector>();
    test_rset<Vector>();

    Vector c;
    Vector const& cc = c;
    ASSERT_SAME_TYPE(typename Vector::reference, decltype(c[0]));
    ASSERT_SAME_TYPE(typename Vector::const_reference, decltype(cc[0]));

    ASSERT_SAME_TYPE(typename Vector::reference, decltype(c.at(0)));
    ASSERT_SAME_TYPE(typename Vector::const_reference, decltype(cc.at(0)));

    ASSERT_SAME_TYPE(typename Vector::reference, decltype(c.front()));
    ASSERT_SAME_TYPE(typename Vector::const_reference, decltype(cc.front()));

    ASSERT_SAME_TYPE(typename Vector::reference, decltype(c.back()));
    ASSERT_SAME_TYPE(typename Vector::const_reference, decltype(cc.back()));
}

constexpr bool tests() {
    test<bv::bidirectional_vector<int>>();
    test<bv::bidirectional_vector<int, min_allocator<int>>>();
    test<bv::bidirectional_vector<int, safe_allocator<int>>>();
    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());
    return 0;
}
