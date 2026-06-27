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

// iterator erase(const_iterator first, const_iterator last);

#include "bidirectional_vector.hpp"
#include "common.h"
#include "min_allocator.h"
#include "moveonly.h"

#include <cassert>
#include <memory>
#include <string>

template <template <class> class Allocator, class T>
constexpr void tests() {
    {
        T arr[] = {T(1), T(2), T(3)};
        using Vector = bv::bidirectional_vector<T, Allocator<T>>;
        using Iterator = typename Vector::reverse_iterator;
        using ConstIterator = typename Vector::const_reverse_iterator;

        // Erase an empty range [first, last): last should be returned
        {
            {
                Vector v;
                Iterator i = v.erase(v.rend(), v.rend());
                assert(v.empty());
                assert(i == v.rend());
            }
            {
                Vector v(arr, arr + 3);
                ConstIterator first = v.crbegin(), last = v.crbegin();
                Iterator i = v.erase(first, last);
                assert(v == Vector(arr, arr + 3));
                assert(i == last);
            }
            {
                Vector v(arr, arr + 3);
                ConstIterator first = v.crbegin() + 1, last = v.crbegin() + 1;
                Iterator i = v.erase(first, last);
                assert(v == Vector(arr, arr + 3));
                assert(i == last);
            }
            {
                Vector v(arr, arr + 3);
                ConstIterator first = v.crbegin(), last = v.crbegin();
                Iterator i = v.erase(first, last);
                assert(v == Vector(arr, arr + 3));
                assert(i == last);
            }
        }

        // Erase non-empty ranges
        {
            // Starting at begin()
            {
                {
                    Vector v(arr, arr + 3);
                    Iterator i = v.erase(v.crbegin(), v.crbegin() + 1);
                    assert(v == Vector(arr, arr + 2));
                    assert(i == v.rbegin());
                }
                {
                    Vector v(arr, arr + 3);
                    Iterator i = v.erase(v.crbegin(), v.crbegin() + 2);
                    assert(v == Vector(arr, arr + 1));
                    assert(i == v.rbegin());
                }
                {
                    Vector v(arr, arr + 3);
                    Iterator i = v.erase(v.crbegin(), v.rend());
                    assert(v.size() == 0);
                    assert(i == v.rbegin());
                }
            }
            {
                Vector v(arr, arr + 3);
                Iterator i = v.erase(v.crbegin() + 1, v.crbegin() + 2);
                assert(v.size() == 2);
                assert(v[0] == arr[0]);
                assert(v[1] == arr[2]);
                assert(i == v.rbegin() + 1);
            }
            {
                Vector v(arr, arr + 3);
                Iterator i = v.erase(v.crbegin() + 1, v.crend());
                assert(v == Vector(arr + 2, arr + 3));
                assert(i == v.rbegin() + 1);
            }
        }
    }
    {
        using InnerVector = bv::bidirectional_vector<T, Allocator<T>>;
        using Vector =
            bv::bidirectional_vector<InnerVector, Allocator<InnerVector>>;
        Vector outer(2, InnerVector(1));
        outer.erase(outer.rbegin(), outer.rbegin());
        assert(outer.size() == 2);
        assert(outer[0].size() == 1);
        assert(outer[1].size() == 1);
    }

    // Make sure bidirectional_vector::erase works with move-only types
    {
        // When non-trivial
        {
            bv::bidirectional_vector<MoveOnly, Allocator<MoveOnly>> v;
            v.emplace_front(1);
            v.emplace_front(2);
            v.emplace_front(3);
            v.erase(v.rbegin(), v.rbegin() + 2);
            assert(v.size() == 1);
            assert(v[0] == MoveOnly(3));
        }
        // When trivial
        {
            bv::bidirectional_vector<TrivialMoveOnly,
                Allocator<TrivialMoveOnly>>
                v;
            v.emplace_front(1);
            v.emplace_front(2);
            v.emplace_front(3);
            v.erase(v.rbegin(), v.rbegin() + 2);
            assert(v.size() == 1);
            assert(v[0] == TrivialMoveOnly(3));
        }
    }
}

namespace {
struct LifeTracker {
    constexpr LifeTracker(unsigned* ptr) noexcept : count(ptr) { ++*count; }
    constexpr LifeTracker(LifeTracker const& other) noexcept
        : count(other.count) {
        ++*count;
    }
    constexpr LifeTracker(LifeTracker&& other) noexcept : count(other.count) {
        ++*count;
    }
    constexpr LifeTracker& operator=(LifeTracker const& other) noexcept {
        count = other.count;
        return *this;
    }
    constexpr LifeTracker& operator=(LifeTracker&& other) noexcept {
        count = other.count;
        return *this;
    }
    constexpr ~LifeTracker() { --*count; }
    unsigned* count;
};
} // namespace

template <template <class> class Allocator>
constexpr void test_back_erase() {
    // Multiple scenarios
    // Erasing backend only, [v.rbegin(), v.rcontiguous_split())
    // 3 scenarios:
    //   1. frontend.size() > distance erased
    //   2. frontend.size() < distance erased (fully dewrapped case)
    //   3. frontend.size() == distance erased (exactly dewrapped case)
    auto live_count = 0u;
    using Vector =
        bv::bidirectional_vector<LifeTracker, Allocator<LifeTracker>>;
    constexpr auto long_range_size = 23;
    auto const long_range = std::views::iota(0, long_range_size) |
        std::views::transform([&](auto) { return LifeTracker(&live_count); });
    {
        // #1
        {
            Vector v(long_range.begin(), long_range.end());
            for (auto i : std::views::iota(0, long_range_size)) {
                auto const [frontend, backend] = v.contiguous_partition();
                if (frontend.size() > 2 && !backend.empty()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }

            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = frontend.size() - 1;
            v.erase(v.crbegin(), v.crbegin() + erased);
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.crcontiguous_split() !=
                v.crend()); // There is still elements in the frontend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure begining of the buffer is still usable
            v.prepend_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
    {
        // #2
        {
            Vector v(long_range.begin(), long_range.end());
            for (auto i : std::views::iota(0, long_range_size)) {
                auto const [frontend, backend] = v.contiguous_partition();
                if (!frontend.empty() && backend.size() > frontend.size()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }

            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = frontend.size() + 1;
            v.erase(v.crbegin(), v.crbegin() + erased);
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.crcontiguous_split() ==
                v.crend()); // There are no more elements in the backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.prepend_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
    {
        // #3
        {
            Vector v(long_range.begin(), long_range.end());
            for (auto i : std::views::iota(0, long_range_size)) {
                auto const [frontend, backend] = v.contiguous_partition();
                if (!frontend.empty() && backend.size() > frontend.size()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = frontend.size();

            v.erase(v.crbegin(), v.crbegin() + erased);
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.crcontiguous_split() ==
                v.crend()); // There are no more elements in the backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.prepend_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
}

template <template <class> class Allocator>
constexpr void test_front_erase() {
    // Multiple scenarios
    // Erasing frontend only, [v.crcontiguous_split(), v.crend())
    // 2 scenarios:
    //   1. frontend.size() < distance erased
    //   2. frontend.size() == distance erased (exactly dewrapped case)
    auto live_count = 0u;
    using Vector =
        bv::bidirectional_vector<LifeTracker, Allocator<LifeTracker>>;
    constexpr auto long_range_size = 23;
    auto const long_range = std::views::iota(0, long_range_size) |
        std::views::transform([&](auto) { return LifeTracker(&live_count); });
    {
        // #1
        {
            Vector v(long_range.begin(), long_range.end());
            for (auto i : std::views::iota(0, long_range_size)) {
                auto const [frontend, backend] = v.contiguous_partition();
                if (frontend.size() > 1) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = frontend.size() - 1;
            v.erase(v.crcontiguous_split(), v.crcontiguous_split() + erased);
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.crcontiguous_split() !=
                v.crend()); // There is still elements in the frontend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure start of the buffer is still usable
            v.prepend_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
    {
        // #2
        {
            Vector v(long_range.begin(), long_range.end());
            for (auto i : std::views::iota(0, long_range_size)) {
                auto const [frontend, backend] = v.contiguous_partition();
                if (!backend.empty() && !frontend.empty()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = frontend.size();
            v.erase(v.crcontiguous_split(), v.crend());
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.crcontiguous_split() ==
                v.crend()); // There are no more elements in the frontend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure start of the buffer is still usable
            v.prepend_range(long_range);
            if (!std::is_constant_evaluated())
                assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
}

template <template <class> class Allocator>
constexpr void test_multisegmented_erase() {
    // Multiple scenarios
    // Erasing an interval that cross both frontend and backend, [a, b) where
    // a < v.crcontiguous_split() && b > v.crcontiguous_split()
    // 3 scenarios:
    //   1. erased distance in the backend > relocated elements (fully dewrapped
    //   case)
    //   2. erased distance in the backend == relocated elements (exactly
    //   dewrapped case)
    //   3. erased distance in the backend < relocated elements (backend will
    //   not be empty)
    auto live_count = 0u;
    using Vector =
        bv::bidirectional_vector<LifeTracker, Allocator<LifeTracker>>;
    constexpr auto long_range_size = 23;
    auto const long_range = std::views::iota(0, long_range_size) |
        std::views::transform([&](auto) { return LifeTracker(&live_count); });
    {
        // #1
        {
            Vector v(long_range.begin(), long_range.end());
            for (auto i : std::views::iota(0, long_range_size)) {
                auto const [frontend, backend] = v.contiguous_partition();
                if (frontend.size() > 2 && backend.size() > frontend.size()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            // In case the implementation doesn't support this
            assert(frontend.size() > 2 && backend.size() > frontend.size());
            auto const relocated = frontend.size() / 2;
            auto const erase_end = v.crend() - relocated;
            assert(backend.size() >= relocated + 1);
            auto const erase_begin = v.crcontiguous_split() - relocated - 1;
            auto const erased = erase_end - erase_begin;
            v.erase(erase_begin, erase_end);

            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.crcontiguous_split() ==
                v.crend()); // No more elements in frontend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure start of the buffer is still usable
            v.prepend_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
    {
        // #2
        {
            Vector v(long_range.begin(), long_range.end());
            for (auto i : std::views::iota(0, long_range_size)) {
                auto const [frontend, backend] = v.contiguous_partition();
                if (frontend.size() > 2 && backend.size() > frontend.size()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            // In case the implementation doesn't support this
            assert(frontend.size() > 2 && backend.size() > frontend.size());
            auto const relocated = frontend.size() / 2;
            auto const erase_end = v.crend() - relocated;
            assert(backend.size() >= relocated);
            auto const erase_begin = v.crcontiguous_split() - relocated;
            auto const erased = erase_end - erase_begin;
            v.erase(erase_begin, erase_end);

            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.crcontiguous_split() ==
                v.crend()); // No more elements in frontend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure start of the buffer is still usable
            v.prepend_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
    {
        // #3
        {
            Vector v(long_range.begin(), long_range.end());
            for (auto i : std::views::iota(0, long_range_size)) {
                auto const [frontend, backend] = v.contiguous_partition();
                if (backend.size() > 2 && frontend.size() > backend.size()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            // In case the implementation doesn't support this
            assert(backend.size() > 2 && frontend.size() > backend.size());
            auto const relocated = frontend.size() / 2;
            auto const erase_end = v.crend() - relocated;
            assert(backend.size() >= relocated);
            auto const erase_begin = v.crcontiguous_split() - 1;
            auto const erased = erase_end - erase_begin;
            v.erase(erase_begin, erase_end);

            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.crcontiguous_split() !=
                v.crend()); // Remaining elements in frontend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure start of the buffer is still usable
            v.prepend_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
}

constexpr bool tests() {
    tests<std::allocator, int>();
    tests<std::allocator, NonTriviallyRelocatable>();
    tests<min_allocator, int>();
    tests<min_allocator, NonTriviallyRelocatable>();
    test_front_erase<std::allocator>();
    test_front_erase<min_allocator>();
    test_back_erase<std::allocator>();
    test_back_erase<min_allocator>();
    test_multisegmented_erase<std::allocator>();
    test_multisegmented_erase<min_allocator>();
    return true;
}

int main(int, char**) {
    tests();
    static_assert(tests());

    // Test for LWG2853:
    // Throws: Nothing unless an exception is thrown by the assignment operator
    // or move assignment operator of T.
    {
        Throws arr[] = {1, 2, 3};
        bv::bidirectional_vector<Throws> v(arr, arr + 3);
        Throws::sThrows = true;
        v.erase(v.rbegin(), --v.rend());
        assert(v.size() == 1);
        v.erase(v.rbegin(), v.rend());
        assert(v.size() == 0);
    }

    // Real world example with std::string, mostly intended to test trivial
    // relocation
    {
        bv::bidirectional_vector<std::string> v;

        // fill the vector with half short string and half long strings
        std::string short_string = "short";
        std::string long_string(256, 'x');
        for (int i = 0; i != 10; ++i) {
            v.push_front(i % 2 == 0 ? short_string : long_string);
        }

        bv::bidirectional_vector<std::string> original = v;

        auto it = v.erase(v.crbegin() + 2, v.crbegin() + 8);
        assert(v.size() == 4);
        assert(v[-1] == original[-1]);
        assert(v[-2] == original[-2]);
        assert(v[-3] == original[-9]);
        assert(v[-4] == original[-10]);
        assert(it == v.rbegin() + 2);
    }

    // Make sure we satisfy the complexity requirement in terms of the number of
    // times the assignment operator is called.
    {
        Tracker tracker;
        bv::bidirectional_vector<TrackedAssignment> v;

        // Set up the vector with 5 elements.
        for (int i = 0; i != 5; ++i) {
            v.emplace_front(&tracker);
        }
        assert(tracker.copy_assignments == 0);
        assert(tracker.move_assignments == 0);

        // Erase elements [3] and [2] from it. Elements [1] [0] should be
        // shifted, so we should see 2 move assignments (and nothing else).
        v.erase(v.rbegin() + 1, v.rbegin() + 3);
        assert(v.size() == 3);
        assert(tracker.copy_assignments == 0);
        assert(tracker.move_assignments == 2);
    }

    return 0;
}
