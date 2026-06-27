// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
// template<container-compatible-range<T> R>
//   constexpr void prepend_range(R&& rg); // C++23

// @bv[clang].compile-flags: -fconstexpr-steps=4000000
// @bv[msvc].compile-flags: /constexpr:steps4000000

#include "bidirectional_vector.hpp"
#include "insert_range_sequence_containers.h"

// Tested cases:
// - different kinds of insertions (prepending an
// {empty/one-element/mid-sized/long range} into an
//   {empty/one-element/full} container);
// - prepending move-only elements;
// - an exception is thrown when copying the elements or when allocating new
// elements.
constexpr bool test() {
    static_assert(test_constraints_prepend_range<bv::bidirectional_vector, int,
        double>());

    for_all_iterators_and_allocators<int, int const*>(
        []<class Iter, class Sent, class Alloc>() {
            test_sequence_prepend_range<bv::bidirectional_vector<int, Alloc>,
                Iter, Sent>([]([[maybe_unused]] auto&& c) {});
        });
    test_sequence_prepend_range_move_only<bv::bidirectional_vector>();

    { // Vector may or may not need to reallocate because of the insertion --
      // make sure to test both cases.
        { // Ensure reallocation happens.
            int in[] = {-1, -2, -3, -4, -5, -6, -7, -8, -9, -10};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8};
            v.shrink_to_fit();
            assert(v.capacity() < v.size() + std::ranges::size(in));

            v.prepend_range(in);
            assert(std::ranges::equal(v,
                std::array{-1, -2, -3, -4, -5, -6, -7, -8, -9, -10, 1, 2, 3, 4,
                    5, 6, 7, 8}));
        }

        { // Ensure no reallocation happens.
            int in[] = {-1, -2, -3, -4, -5, -6, -7, -8, -9, -10};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8};
            v.reserve(v.size() + std::ranges::size(in));
            assert(v.capacity() >= v.size() + std::ranges::size(in));

            v.prepend_range(in);
            assert(std::ranges::equal(v,
                std::array{-1, -2, -3, -4, -5, -6, -7, -8, -9, -10, 1, 2, 3, 4,
                    5, 6, 7, 8}));
        }
    }

    return true;
}

int main(int, char**) {
    test();
    static_assert(test());

    test_prepend_range_exception_safety_throwing_copy<
        bv::bidirectional_vector>();
    test_prepend_range_exception_safety_throwing_allocator<
        bv::bidirectional_vector, int>();

    return 0;
}
