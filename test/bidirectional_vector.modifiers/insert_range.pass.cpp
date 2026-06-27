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
//   constexpr iterator insert_range(const_iterator position, R&& rg); // C++23

// @bv[clang].compile-flags: -fconstexpr-steps=4000000
// @bv[msvc].compile-flags: /constexpr:steps4000000

#include "bidirectional_vector.hpp"
#include "insert_range_sequence_containers.h"

#include <sstream>

// Tested cases:
// - different kinds of insertions (inserting an
// {empty/one-element/mid-sized/long range} into an
//   {empty/one-element/full} container at the {beginning/middle/end});
// - inserting move-only elements;
// - an exception is thrown when copying the elements or when allocating new
// elements.

constexpr bool test() {
    for_all_iterators_and_allocators<int, int const*>(
        []<class Iter, class Sent, class Alloc>() {
            test_sequence_insert_range<bv::bidirectional_vector<int, Alloc>,
                Iter, Sent>([]([[maybe_unused]] auto&& c) {});
        });
    test_sequence_insert_range_move_only<bv::bidirectional_vector>();

    { // Vector may or may not need to reallocate because of the insertion --
      // make sure to test both cases.
        { // Ensure reallocation happens.
            int in[] = {-1, -2, -3, -4, -5, -6, -7, -8, -9, -10};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8};
            v.shrink_to_fit();
            assert(v.capacity() < v.size() + std::ranges::size(in));

            v.insert_range(v.end(), in);
            assert(std::ranges::equal(v,
                std::array{1, 2, 3, 4, 5, 6, 7, 8, -1, -2, -3, -4, -5, -6, -7,
                    -8, -9, -10}));
        }

        { // Ensure no reallocation happens.
            int in[] = {-1, -2, -3, -4, -5, -6, -7, -8, -9, -10};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8};
            v.reserve(v.size() + std::ranges::size(in));
            assert(v.capacity() >= v.size() + std::ranges::size(in));

            v.insert_range(v.end(), in);
            assert(std::ranges::equal(v,
                std::array{1, 2, 3, 4, 5, 6, 7, 8, -1, -2, -3, -4, -5, -6, -7,
                    -8, -9, -10}));
        }

        { // Ensure input-only sized ranges are accepted.
            using input_iter = cpp20_input_iterator<int const*>;
            int const in[]{1, 2, 3, 4};
            bv::bidirectional_vector<int> v{-5, -6};
            v.insert_range(v.begin(),
                std::views::counted(input_iter{std::ranges::begin(in)},
                    std::ranges::ssize(in)));
            assert(std::ranges::equal(
                v, bv::bidirectional_vector<int>{1, 2, 3, 4, -5, -6}));
        }
    }

    { // Ensure that insert_range doesn't use unexpected assignment.
        struct Wrapper {
            constexpr Wrapper(int n) : n_(n) {}
            void operator=(int) = delete;

            int n_;
        };

        int a[]{1, 2, 3, 4, 5};
        bv::bidirectional_vector<Wrapper> v;
        v.insert_range(v.end(), a);
        assert(v.size() == std::size(a));
        for (std::size_t i = 0; i != std::size(a); ++i)
            assert(v[i].n_ == a[i]);
    }

    return true;
}

void test_counted_istream_view() {
    std::istringstream is{"1 2 3 4"};
    auto vals = std::views::istream<int>(is);
    bv::bidirectional_vector<int> v;
    v.insert_range(v.end(), std::views::counted(vals.begin(), 3));
    assert(v == (bv::bidirectional_vector{1, 2, 3}));
}

int main(int, char**) {
    test();
    // static_assert(test());

    static_assert(
        test_constraints_insert_range<bv::bidirectional_vector, int, double>());

    test_insert_range_exception_safety_throwing_copy<
        bv::bidirectional_vector>();
    test_insert_range_exception_safety_throwing_allocator<
        bv::bidirectional_vector, int>();

    test_counted_istream_view();

    return 0;
}
