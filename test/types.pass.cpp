// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// Test nested types and default template args:

// template <class T, class Allocator = allocator<T> >
// class bidirectional_vector
// {
// public:
//     typedef T                                        value_type;
//     typedef Allocator                                allocator_type;
//     typedef typename allocator_type::reference       reference;
//     typedef typename allocator_type::const_reference const_reference;
//     typedef implementation-defined                   iterator;
//     typedef implementation-defined                   const_iterator;
//     typedef typename allocator_type::size_type       size_type;
//     typedef typename allocator_type::difference_type difference_type;
//     typedef typename allocator_type::pointer         pointer;
//     typedef typename allocator_type::const_pointer   const_pointer;
//     typedef implementation-defined                   reverse_iterator;
//     typedef implementation-defined                   const_reverse_iterator;
// };

#include "bidirectional_vector.hpp"
#include "copyable.h"
#include "min_allocator.h"
#include "test_allocator.h"

#include <iterator>
#include <type_traits>

struct A {
    bv::bidirectional_vector<A> v;
}; // incomplete type support

template <class T, class Allocator>
void test() {
    typedef bv::bidirectional_vector<T, Allocator> C;

    static_assert((std::is_same<typename C::value_type, T>::value), "");
    static_assert(
        (std::is_same<typename C::value_type,
            typename std::allocator_traits<Allocator>::value_type>::value),
        "");
    static_assert(
        (std::is_same<typename C::allocator_type, Allocator>::value), "");
    static_assert(
        (std::is_same<typename C::size_type,
            typename std::allocator_traits<Allocator>::size_type>::value),
        "");
    static_assert(
        (std::is_same<typename C::difference_type,
            typename std::allocator_traits<Allocator>::difference_type>::value),
        "");
    static_assert(
        (std::is_same<typename C::reference,
            typename std::allocator_traits<Allocator>::value_type&>::value),
        "");
    static_assert(
        (std::is_same<typename C::const_reference,
            typename std::allocator_traits<Allocator>::value_type const&>::
                value),
        "");
    static_assert(
        (std::is_same<typename C::pointer,
            typename std::allocator_traits<Allocator>::pointer>::value),
        "");
    static_assert(
        (std::is_same<typename C::const_pointer,
            typename std::allocator_traits<Allocator>::const_pointer>::value),
        "");

    static_assert((std::is_signed<typename C::difference_type>::value), "");
    static_assert((std::is_unsigned<typename C::size_type>::value), "");
    static_assert((std::is_same<typename C::difference_type,
                      typename std::iterator_traits<
                          typename C::iterator>::difference_type>::value),
        "");
    static_assert((std::is_same<typename C::difference_type,
                      typename std::iterator_traits<
                          typename C::const_iterator>::difference_type>::value),
        "");

    static_assert((std::is_same<typename std::iterator_traits<
                                    typename C::iterator>::iterator_category,
                      std::random_access_iterator_tag>::value),
        "");
    static_assert(
        (std::is_same<typename std::iterator_traits<
                          typename C::const_iterator>::iterator_category,
            std::random_access_iterator_tag>::value),
        "");
}

int main(int, char**) {
    test<int, test_allocator<int>>();
    test<int*, std::allocator<int*>>();
    test<Copyable, test_allocator<Copyable>>();
    static_assert((std::is_same<bv::bidirectional_vector<char>::allocator_type,
                      std::allocator<char>>::value),
        "");
    {
        typedef bv::bidirectional_vector<int, min_allocator<int>> C;
        static_assert((std::is_same<C::value_type, int>::value), "");
        static_assert(
            (std::is_same<C::allocator_type, min_allocator<int>>::value), "");
        static_assert((std::is_same<C::reference, int&>::value), "");
        static_assert(
            (std::is_same<C::const_reference, int const&>::value), "");
        static_assert((std::is_same<C::pointer, min_pointer<int>>::value), "");
        static_assert(
            (std::is_same<C::const_pointer, min_pointer<int const>>::value),
            "");

        static_assert((std::is_signed<typename C::difference_type>::value), "");
        static_assert((std::is_unsigned<typename C::size_type>::value), "");
        static_assert((std::is_same<typename C::difference_type,
                          typename std::iterator_traits<
                              typename C::iterator>::difference_type>::value),
            "");
        static_assert(
            (std::is_same<typename C::difference_type,
                typename std::iterator_traits<
                    typename C::const_iterator>::difference_type>::value),
            "");
    }

    return 0;
}
