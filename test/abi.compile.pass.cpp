// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "bidirectional_vector.hpp"
#include "min_allocator.h"
#include "test_allocator.h"

#include <cstdint>

template <class T>
class small_pointer {
public:
    using value_type = T;
    using difference_type = std::int16_t;
    using pointer = small_pointer;
    using reference = T&;
    using iterator_category = std::random_access_iterator_tag;

private:
    std::uint16_t offset;
};

template <class T>
class small_iter_allocator {
public:
    using value_type = T;
    using pointer = small_pointer<T>;
    using size_type = std::int16_t;
    using difference_type = std::int16_t;

    small_iter_allocator() noexcept {}

    template <class U>
    small_iter_allocator(small_iter_allocator<U>) noexcept {}

    T* allocate(std::size_t n);
    void deallocate(T* p, std::size_t);

    friend bool operator==(small_iter_allocator, small_iter_allocator) {
        return true;
    }
    friend bool operator!=(small_iter_allocator, small_iter_allocator) {
        return false;
    }
};

struct allocator_base {};

// Make sure that types with a common base type don't get broken. See
// https://llvm.org/PR154146
template <class T>
struct common_base_allocator : allocator_base {
    using value_type = T;

    common_base_allocator() noexcept {}

    template <class U>
    common_base_allocator(common_base_allocator<U>) noexcept {}

    T* allocate(std::size_t n);
    void deallocate(T* p, std::size_t);

    friend bool operator==(common_base_allocator, common_base_allocator) {
        return true;
    }
    friend bool operator!=(common_base_allocator, common_base_allocator) {
        return false;
    }
};

struct user_struct {
    bv::bidirectional_vector<int, common_base_allocator<int>> v;
    [[no_unique_address]] common_base_allocator<int> a;
};

#if __SIZE_WIDTH__ == 64
// Validate compiler ABI
static_assert(sizeof(user_struct) == 32, "");
static_assert(alignof(user_struct) == 8, "");

static_assert(sizeof(bv::bidirectional_vector<int>) == 32, "");
static_assert(
    sizeof(bv::bidirectional_vector<int, min_allocator<int>>) == 32, "");
static_assert(
    sizeof(bv::bidirectional_vector<int, test_allocator<int>>) == 48, "");
static_assert(
    sizeof(bv::bidirectional_vector<int, small_iter_allocator<int>>) == 8, "");

static_assert(sizeof(bv::bidirectional_vector<char>) == 32, "");
static_assert(
    sizeof(bv::bidirectional_vector<char, min_allocator<char>>) == 32, "");
static_assert(
    sizeof(bv::bidirectional_vector<char, test_allocator<char>>) == 48, "");
static_assert(
    sizeof(bv::bidirectional_vector<char, small_iter_allocator<char>>) == 8,
    "");

static_assert(alignof(bv::bidirectional_vector<int>) == 8, "");
static_assert(
    alignof(bv::bidirectional_vector<int, min_allocator<int>>) == 8, "");
static_assert(
    alignof(bv::bidirectional_vector<int, test_allocator<int>>) == 8, "");
static_assert(
    alignof(bv::bidirectional_vector<int, small_iter_allocator<int>>) == 2, "");

static_assert(alignof(bv::bidirectional_vector<char>) == 8, "");
static_assert(
    alignof(bv::bidirectional_vector<char, min_allocator<char>>) == 8, "");
static_assert(
    alignof(bv::bidirectional_vector<char, test_allocator<char>>) == 8, "");
static_assert(
    alignof(bv::bidirectional_vector<char, small_iter_allocator<char>>) == 2,
    "");

#elif __SIZE_WIDTH__ == 32
static_assert(sizeof(user_struct) == 16, "");
static_assert(alignof(user_struct) == 4, "");

static_assert(sizeof(bv::bidirectional_vector<int>) == 16, "");
static_assert(
    sizeof(bv::bidirectional_vector<int, min_allocator<int>>) == 16, "");
static_assert(
    sizeof(bv::bidirectional_vector<int, test_allocator<int>>) == 28, "");
static_assert(
    sizeof(bv::bidirectional_vector<int, small_iter_allocator<int>>) == 8, "");

static_assert(sizeof(bv::bidirectional_vector<char>) == 16, "");
static_assert(
    sizeof(bv::bidirectional_vector<char, min_allocator<char>>) == 16, "");
static_assert(
    sizeof(bv::bidirectional_vector<char, test_allocator<char>>) == 28, "");
static_assert(
    sizeof(bv::bidirectional_vector<char, small_iter_allocator<char>>) == 8,
    "");

static_assert(alignof(bv::bidirectional_vector<int>) == 4, "");
static_assert(
    alignof(bv::bidirectional_vector<int, min_allocator<int>>) == 4, "");
static_assert(
    alignof(bv::bidirectional_vector<int, test_allocator<int>>) == 4, "");
static_assert(
    alignof(bv::bidirectional_vector<int, small_iter_allocator<int>>) == 2, "");

static_assert(alignof(bv::bidirectional_vector<char>) == 4, "");
static_assert(
    alignof(bv::bidirectional_vector<char, min_allocator<char>>) == 4, "");
static_assert(
    alignof(bv::bidirectional_vector<char, test_allocator<char>>) == 4, "");
static_assert(
    alignof(bv::bidirectional_vector<char, small_iter_allocator<char>>) == 2,
    "");

#else
#  error std::size_t has an unexpected size
#endif
