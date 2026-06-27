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
//   constexpr void assign_range(R&& rg); // C++23

#include "bidirectional_vector.hpp"
#include "insert_range_sequence_containers.h"

#include <sstream>

// Tested cases:
// - different kinds of assignments (assigning an
// {empty/one-element/mid-sized/long range} to an
//   {empty/one-element/full} container);
// - assigning move-only elements;
// - an exception is thrown when copying the elements or when allocating new
// elements.
constexpr bool test() {
    static_assert(
        test_constraints_assign_range<bv::bidirectional_vector, int, double>());

    for_all_iterators_and_allocators<int, int const*>(
        []<class Iter, class Sent, class Alloc>() {
            test_sequence_assign_range<bv::bidirectional_vector<int, Alloc>,
                Iter, Sent>([]([[maybe_unused]] auto&& c) {});
        });
    test_sequence_assign_range_move_only<bv::bidirectional_vector>();

    { // Vector may or may not need to reallocate because of the assignment --
      // make sure to test both cases.
        { // Ensure reallocation happens.
            int in[] = {-1, -2, -3, -4, -5, -6, -7, -8, -9, -10};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8};
            v.shrink_to_fit();
            assert(v.capacity() < v.size() + std::ranges::size(in));

            v.assign_range(in);
            assert(std::ranges::equal(v, in));
        }

        { // Ensure no reallocation happens -- the input range is shorter than
          // the vector.
            int in[] = {-1, -2, -3, -4, -5};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8};

            v.assign_range(in);
            assert(std::ranges::equal(v, in));
        }

        { // Ensure no reallocation happens -- the input range is longer than
          // the vector but within capacity.
            int in[] = {-1, -2, -3, -4, -5, -6, -7, -8};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5};
            v.reserve(std::ranges::size(in));
            assert(v.capacity() >= std::ranges::size(in));

            v.assign_range(in);
            assert(std::ranges::equal(v, in));
        }

        { // Ensure input-only sized ranges are accepted.
            using input_iter = cpp20_input_iterator<int const*>;
            int const in[]{1, 2, 3, 4};
            bv::bidirectional_vector<int> v;
            v.assign_range(std::views::counted(
                input_iter{std::ranges::begin(in)}, std::ranges::ssize(in)));
            assert(std::ranges::equal(
                v, bv::bidirectional_vector<int>{1, 2, 3, 4}));
        }
    }

    return true;
}

void test_counted_istream_view() {
    std::istringstream is{"1 2 3 4"};
    auto vals = std::views::istream<int>(is);
    bv::bidirectional_vector<int> v;
    v.assign_range(std::views::counted(vals.begin(), 3));
    assert(v == (bv::bidirectional_vector{1, 2, 3}));
}

int main(int, char**) {
    test();
    static_assert(test());

    test_assign_range_exception_safety_throwing_copy<
        bv::bidirectional_vector>();
    test_assign_range_exception_safety_throwing_allocator<
        bv::bidirectional_vector, int>();
    test_counted_istream_view();

    return 0;
}
