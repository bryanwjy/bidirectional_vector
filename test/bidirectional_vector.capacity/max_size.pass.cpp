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

// size_type max_size() const;

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "sized_allocator.h"
#include "test_allocator.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>

template <typename T, typename Alloc>
constexpr void test(bv::bidirectional_vector<T, Alloc> const& v) {
    using Vector = bv::bidirectional_vector<T, Alloc>;
    using alloc_traits = std::allocator_traits<typename Vector::allocator_type>;
    using size_type = typename Vector::size_type;
    using difference_type = typename Vector::difference_type;
    size_type const max_dist =
        static_cast<size_type>(std::numeric_limits<difference_type>::max());
    size_type const max_alloc = alloc_traits::max_size(v.get_allocator());
    assert(v.max_size() <= max_dist);
    assert(v.max_size() <= max_alloc);
    assert(v.max_size() == std::min<size_type>(max_dist, max_alloc - 1));
}

constexpr bool tests() {
    {
        typedef limited_allocator<int, 10> A;
        typedef bv::bidirectional_vector<int, A> C;
        C c;
        assert(c.max_size() <= 10);
        assert(c.max_size() == 9);
    }
    {
        typedef limited_allocator<int, (std::size_t)-1> A;
        typedef bv::bidirectional_vector<int, A> C;
        C::size_type const max_dist = static_cast<C::size_type>(
            std::numeric_limits<C::difference_type>::max());
        C c;
        assert(c.max_size() <= max_dist);
        assert(c.max_size() == max_dist);
    }
    {
        typedef bv::bidirectional_vector<char> C;
        C::size_type const max_dist = static_cast<C::size_type>(
            std::numeric_limits<C::difference_type>::max());
        C c;
        assert(c.max_size() <= max_dist);
        assert(c.max_size() <= alloc_max_size(c.get_allocator()));
        assert(c.max_size() ==
            std::min(max_dist, alloc_max_size(c.get_allocator())));
    }

    // Test with various allocators and different size_type
    {
        test(bv::bidirectional_vector<int>());
        test(bv::bidirectional_vector<short, std::allocator<short>>());
        test(bv::bidirectional_vector<unsigned, min_allocator<unsigned>>());
        test(bv::bidirectional_vector<char, test_allocator<char>>(
            test_allocator<char>(1)));
        test(
            bv::bidirectional_vector<std::size_t, other_allocator<std::size_t>>(
                other_allocator<std::size_t>(5)));
        test(bv::bidirectional_vector<int,
            sized_allocator<int, std::uint8_t, std::int8_t>>());
        test(bv::bidirectional_vector<int,
            sized_allocator<int, std::uint16_t, std::int16_t>>());
        test(bv::bidirectional_vector<int,
            sized_allocator<int, std::uint32_t, std::int32_t>>());
        test(bv::bidirectional_vector<int,
            sized_allocator<int, std::uint64_t, std::int64_t>>());
        test(bv::bidirectional_vector<int,
            limited_allocator<int, static_cast<std::size_t>(-1)>>());
        test(bv::bidirectional_vector<int,
            limited_allocator<int, static_cast<std::size_t>(-1) / 2>>());
        test(bv::bidirectional_vector<int,
            limited_allocator<int, static_cast<std::size_t>(-1) / 4>>());
    }

    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());

    return 0;
}
