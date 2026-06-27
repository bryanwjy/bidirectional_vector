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

// template <class InputIter> vector(InputIter first, InputIter last,
//                                   const allocator_type& a);

#include "bidirectional_vector.hpp"
#include "container_test_types.h"
#include "emplace_constructible.h"
#include "min_allocator.h"
#include "test_iterators.h"

#include <cassert>
#include <cstddef>

template <class C, class Iterator, class A>
constexpr void test(Iterator first, Iterator last, A const& a) {
    C c(first, last, a);
    assert(c.size() == static_cast<std::size_t>(std::distance(first, last)));
    for (typename C::const_iterator i = c.cbegin(), e = c.cend(); i != e;
        ++i, ++first)
        assert(*i == *first);
}

template <class T>
struct implicit_conv_allocator : min_allocator<T> {
    constexpr implicit_conv_allocator(void*) {}
    constexpr implicit_conv_allocator(implicit_conv_allocator const&) = default;

    template <class U>
    constexpr implicit_conv_allocator(implicit_conv_allocator<U>) {}
};

constexpr void basic_tests() {
    {
        int a[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 8, 7, 6, 5, 4, 3, 1, 0};
        int* an = a + sizeof(a) / sizeof(a[0]);
        std::allocator<int> alloc;
        test<bv::bidirectional_vector<int>>(cpp17_input_iterator<int const*>(a),
            cpp17_input_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int>>(forward_iterator<int const*>(a),
            forward_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int>>(
            bidirectional_iterator<int const*>(a),
            bidirectional_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int>>(
            random_access_iterator<int const*>(a),
            random_access_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int>>(a, an, alloc);
    }
    {
        int a[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 8, 7, 6, 5, 4, 3, 1, 0};
        int* an = a + sizeof(a) / sizeof(a[0]);
        min_allocator<int> alloc;
        test<bv::bidirectional_vector<int, min_allocator<int>>>(
            cpp17_input_iterator<int const*>(a),
            cpp17_input_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int, min_allocator<int>>>(
            forward_iterator<int const*>(a), forward_iterator<int const*>(an),
            alloc);
        test<bv::bidirectional_vector<int, min_allocator<int>>>(
            bidirectional_iterator<int const*>(a),
            bidirectional_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int, min_allocator<int>>>(
            random_access_iterator<int const*>(a),
            random_access_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int, min_allocator<int>>>(a, an, alloc);
        test<bv::bidirectional_vector<int, implicit_conv_allocator<int>>>(
            a, an, nullptr);
    }
    {
        int a[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 8, 7, 6, 5, 4, 3, 1, 0};
        int* an = a + sizeof(a) / sizeof(a[0]);
        safe_allocator<int> alloc;
        test<bv::bidirectional_vector<int, safe_allocator<int>>>(
            cpp17_input_iterator<int const*>(a),
            cpp17_input_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int, safe_allocator<int>>>(
            forward_iterator<int const*>(a), forward_iterator<int const*>(an),
            alloc);
        test<bv::bidirectional_vector<int, safe_allocator<int>>>(
            bidirectional_iterator<int const*>(a),
            bidirectional_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int, safe_allocator<int>>>(
            random_access_iterator<int const*>(a),
            random_access_iterator<int const*>(an), alloc);
        test<bv::bidirectional_vector<int, safe_allocator<int>>>(a, an, alloc);
    }

    // Regression test for https://llvm.org/PR47497
    {
        min_allocator<int> alloc;
        bv::bidirectional_vector<int, min_allocator<int>> v1(
            {}, forward_iterator<int const*>{}, alloc);
        bv::bidirectional_vector<int, min_allocator<int>> v2(
            forward_iterator<int const*>{}, {}, alloc);
    }
}

constexpr void emplaceable_concept_tests() {
    int arr1[] = {42};
    int arr2[] = {1, 101, 42};
    {
        using T = EmplaceConstructible<int>;
        using It = forward_iterator<int*>;
        using Alloc = std::allocator<T>;
        Alloc a;
        {
            bv::bidirectional_vector<T> v(It(arr1), It(std::end(arr1)), a);
            assert(v[0].value == 42);
        }
        {
            bv::bidirectional_vector<T> v(It(arr2), It(std::end(arr2)), a);
            assert(v[0].value == 1);
            assert(v[1].value == 101);
            assert(v[2].value == 42);
        }
    }
    {
        using T = EmplaceConstructibleAndMoveInsertable<int>;
        using It = cpp17_input_iterator<int*>;
        using Alloc = std::allocator<T>;
        Alloc a;
        {
            bv::bidirectional_vector<T> v(It(arr1), It(std::end(arr1)), a);
            assert(v[0].copied == 0);
            assert(v[0].value == 42);
        }
        {
            bv::bidirectional_vector<T> v(It(arr2), It(std::end(arr2)), a);
            assert(v[0].value == 1);
            assert(v[1].value == 101);
            assert(v[2].copied == 0);
            assert(v[2].value == 42);
        }
    }
}

void test_ctor_under_alloc() {
    int arr1[] = {42};
    int arr2[] = {1, 101, 42};
    {
        using C = TCT::vector<>;
        using It = forward_iterator<int*>;
        using Alloc = typename C::allocator_type;
        Alloc a;
        {
            ExpectConstructGuard<int&> G(1);
            C v(It(arr1), It(std::end(arr1)), a);
        }
        {
            ExpectConstructGuard<int&> G(3);
            C v(It(arr2), It(std::end(arr2)), a);
        }
    }
    {
        using C = TCT::vector<>;
        using It = cpp17_input_iterator<int*>;
        using Alloc = typename C::allocator_type;
        Alloc a;
        {
            ExpectConstructGuard<int&> G(1);
            C v(It(arr1), It(std::end(arr1)), a);
        }
        {
            // ExpectConstructGuard<int&> G(3);
            // C v(It(arr2), It(std::end(arr2)), a);
        }
    }
}

constexpr bool test() {
    basic_tests();
    // emplaceable_concept_tests(); // See PR34898

    return true;
}

int main(int, char**) {
    test();
    static_assert(test());
    test_ctor_under_alloc();

    return 0;
}