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

template <class Container, class Iter, class Sent, class Validate>
constexpr void test_sequence_rinsert_range(Validate validate) {
    using T = typename Container::value_type;
    using D = typename Container::difference_type;
    auto get_pos = [](auto& c, auto& test_case) {
        return std::ranges::next(c.rbegin(), static_cast<D>(test_case.index));
    };

    auto test = [&](auto& test_case) {
        auto reverse = test_case.initial | std::views::reverse;
        Container c(reverse.begin(), reverse.end());
        auto in = wrap_input<Iter, Sent>(test_case.input);
        auto pos = get_pos(c, test_case);

        auto result = c.insert_range(pos, in);
        assert(result == get_pos(c, test_case));
        validate(c);
        auto const initial_size = std::ranges::distance(test_case.initial);
        auto const input_size = std::ranges::distance(test_case.input);

        auto const input_rbegin = c.rbegin() + test_case.index;
        auto const head = std::ranges::subrange(c.rbegin(), input_rbegin);
        auto const tail =
            std::ranges::subrange(input_rbegin + input_size, c.rend());
        auto const input_end = c.end() - test_case.index;
        auto const input =
            std::ranges::subrange(input_end - input_size, input_end);

        auto const exp_input_begin =
            test_case.expected.begin() + test_case.index;
        auto const exp_head =
            std::ranges::subrange(test_case.expected.begin(), exp_input_begin);
        auto const exp_tail = std::ranges::subrange(
            exp_input_begin + input_size, test_case.expected.end());

        auto const exp_input = std::ranges::subrange(
            exp_input_begin, exp_input_begin + input_size);

        return std::ranges::equal(input, exp_input) &&
            std::ranges::equal(head, exp_head) &&
            std::ranges::equal(tail, exp_tail);
    };

    { // Empty container.
        // empty_c.insert_range(end, empty_range)
        assert(test(EmptyContainer_EmptyRange<T>));
        // empty_c.insert_range(end, one_element_range)
        assert(test(EmptyContainer_OneElementRange<T>));
        // empty_c.insert_range(end, mid_range)
        assert(test(EmptyContainer_MidRange<T>));
    }

    { // One-element container.
        // one_element_c.insert_range(begin, empty_range)
        assert(test(OneElementContainer_Begin_EmptyRange<T>));
        // one_element_c.insert_range(end, empty_range)
        assert(test(OneElementContainer_End_EmptyRange<T>));
        // one_element_c.insert_range(begin, one_element_range)
        assert(test(OneElementContainer_Begin_OneElementRange<T>));
        // one_element_c.insert_range(end, one_element_range)
        assert(test(OneElementContainer_End_OneElementRange<T>));
        // one_element_c.insert_range(begin, mid_range)
        assert(test(OneElementContainer_Begin_MidRange<T>));
        // one_element_c.insert_range(end, mid_range)
        assert(test(OneElementContainer_End_MidRange<T>));
    }

    { // Full container.
        // full_container.insert_range(begin, empty_range)
        assert(test(FullContainer_Begin_EmptyRange<T>));
        // full_container.insert_range(mid, empty_range)
        assert(test(FullContainer_Mid_EmptyRange<T>));
        // full_container.insert_range(end, empty_range)
        assert(test(FullContainer_End_EmptyRange<T>));
        // full_container.insert_range(begin, one_element_range)
        assert(test(FullContainer_Begin_OneElementRange<T>));
        // full_container.insert_range(end, one_element_range)
        assert(test(FullContainer_Mid_OneElementRange<T>));
        // full_container.insert_range(end, one_element_range)
        assert(test(FullContainer_End_OneElementRange<T>));
        // full_container.insert_range(begin, mid_range)
        assert(test(FullContainer_Begin_MidRange<T>));
        // full_container.insert_range(mid, mid_range)
        assert(test(FullContainer_Mid_MidRange<T>));
        // full_container.insert_range(end, mid_range)
        assert(test(FullContainer_End_MidRange<T>));
        // full_container.insert_range(begin, long_range)
        assert(test(FullContainer_Begin_LongRange<T>));
        // full_container.insert_range(mid, long_range)
        assert(test(FullContainer_Mid_LongRange<T>));
        // full_container.insert_range(end, long_range)
        assert(test(FullContainer_End_LongRange<T>));
    }
}

template <template <class...> class Container>
constexpr void test_sequence_rinsert_range_move_only() {
    MoveOnly input[5];
    std::ranges::subrange in(
        std::move_iterator{input}, std::move_iterator{input + 5});

    Container<MoveOnly> c;
    c.insert_range(c.end(), in);
}

constexpr bool test() {
    for_all_iterators_and_allocators<int, int const*>(
        []<class Iter, class Sent, class Alloc>() {
            test_sequence_rinsert_range<bv::bidirectional_vector<int, Alloc>,
                Iter, Sent>([]([[maybe_unused]] auto&& c) {});
        });
    test_sequence_rinsert_range_move_only<bv::bidirectional_vector>();

    { // Vector may or may not need to reallocate because of the insertion --
      // make sure to test both cases.
        { // Ensure reallocation happens.
            int in[] = {-1, -2, -3, -4, -5, -6, -7, -8, -9, -10};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8};
            v.shrink_to_fit();
            assert(v.capacity() < v.size() + std::ranges::size(in));

            v.insert_range(v.rend(), in);
            assert(std::ranges::equal(v,
                std::array{-1, -2, -3, -4, -5, -6, -7, -8, -9, -10, 1, 2, 3, 4,
                    5, 6, 7, 8}));
        }

        { // Ensure no reallocation happens.
            int in[] = {-1, -2, -3, -4, -5, -6, -7, -8, -9, -10};
            bv::bidirectional_vector<int> v = {1, 2, 3, 4, 5, 6, 7, 8};
            v.reserve(v.size() + std::ranges::size(in));
            assert(v.capacity() >= v.size() + std::ranges::size(in));

            v.insert_range(v.rend(), in);
            assert(std::ranges::equal(v,
                std::array{-1, -2, -3, -4, -5, -6, -7, -8, -9, -10, 1, 2, 3, 4,
                    5, 6, 7, 8}));
        }

        { // Ensure input-only sized ranges are accepted.
            using input_iter = cpp20_input_iterator<int const*>;
            int const in[]{1, 2, 3, 4};
            bv::bidirectional_vector<int> v{-5, -6};
            v.insert_range(v.rbegin(),
                std::views::counted(input_iter{std::ranges::begin(in)},
                    std::ranges::ssize(in)));
            assert(std::ranges::equal(
                v, bv::bidirectional_vector<int>{-5, -6, 1, 2, 3, 4}));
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
        v.insert_range(v.rend(), a);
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
    v.insert_range(v.rend(), std::views::counted(vals.begin(), 3));
    assert(v == (bv::bidirectional_vector{1, 2, 3}));
}

template <template <class...> class Container>
void test_rinsert_range_exception_safety_throwing_copy() {
    constexpr int ThrowOn = 3;
    using T = ThrowingCopy<ThrowOn>;
    test_exception_safety_throwing_copy<ThrowOn, /*Size=*/5>(
        [](T* from, T* to) {
            Container<T> c;
            c.insert_range(c.rend(), std::ranges::subrange(from, to));
        });
}

template <template <class...> class Container, class T>
void test_rinsert_range_exception_safety_throwing_allocator() {
    T in[] = {0, 1};

    try {
        ThrowingAllocator<T> alloc;

        globalMemCounter.reset();
        Container<T, ThrowingAllocator<T>> c(alloc);
        c.insert_range(c.rend(), in);
        assert(false); // The function call above should throw.

    } catch (int) {
        assert(globalMemCounter.new_called == globalMemCounter.delete_called);
    }
}

int main(int, char**) {
    test();
    static_assert(test());

    static_assert(
        test_constraints_insert_range<bv::bidirectional_vector, int, double>());

    test_rinsert_range_exception_safety_throwing_copy<
        bv::bidirectional_vector>();
    test_rinsert_range_exception_safety_throwing_allocator<
        bv::bidirectional_vector, int>();

    test_counted_istream_view();

    return 0;
}
