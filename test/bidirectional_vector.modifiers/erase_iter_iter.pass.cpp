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
        using Iterator = typename Vector::iterator;
        using ConstIterator = typename Vector::const_iterator;

        // Erase an empty range [first, last): last should be returned
        {
            {
                Vector v;
                Iterator i = v.erase(v.end(), v.end());
                assert(v.empty());
                assert(i == v.end());
            }
            {
                Vector v(arr, arr + 3);
                ConstIterator first = v.cbegin(), last = v.cbegin();
                Iterator i = v.erase(first, last);
                assert(v == Vector(arr, arr + 3));
                assert(i == last);
            }
            {
                Vector v(arr, arr + 3);
                ConstIterator first = v.cbegin() + 1, last = v.cbegin() + 1;
                Iterator i = v.erase(first, last);
                assert(v == Vector(arr, arr + 3));
                assert(i == last);
            }
            {
                Vector v(arr, arr + 3);
                ConstIterator first = v.cbegin(), last = v.cbegin();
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
                    Iterator i = v.erase(v.cbegin(), v.cbegin() + 1);
                    assert(v == Vector(arr + 1, arr + 3));
                    assert(i == v.begin());
                }
                {
                    Vector v(arr, arr + 3);
                    Iterator i = v.erase(v.cbegin(), v.cbegin() + 2);
                    assert(v == Vector(arr + 2, arr + 3));
                    assert(i == v.begin());
                }
                {
                    Vector v(arr, arr + 3);
                    Iterator i = v.erase(v.cbegin(), v.end());
                    assert(v.size() == 0);
                    assert(i == v.begin());
                }
            }
            {
                Vector v(arr, arr + 3);
                Iterator i = v.erase(v.cbegin() + 1, v.cbegin() + 2);
                assert(v.size() == 2);
                assert(v[0] == arr[0]);
                assert(v[1] == arr[2]);
                assert(i == v.begin() + 1);
            }
            {
                Vector v(arr, arr + 3);
                Iterator i = v.erase(v.cbegin() + 1, v.cend());
                assert(v == Vector(arr, arr + 1));
                assert(i == v.begin() + 1);
            }
        }
        {
            {
                Vector v(arr, arr + 3);
                Iterator i = v.erase(v.cbegin() + 1, v.cbegin() + 2);
                assert(v.size() == 2);
                assert(v[0] == arr[0]);
                assert(v[1] == arr[2]);
                assert(i == v.begin() + 1);
            }
            {
                Vector v(arr, arr + 3);
                Iterator i = v.erase(v.cbegin() + 1, v.cend());
                assert(v == Vector(arr, arr + 1));
                assert(i == v.begin() + 1);
            }
        }
    }
    {
        using InnerVector = bv::bidirectional_vector<T, Allocator<T>>;
        using Vector =
            bv::bidirectional_vector<InnerVector, Allocator<InnerVector>>;
        Vector outer(2, InnerVector(1));
        outer.erase(outer.begin(), outer.begin());
        assert(outer.size() == 2);
        assert(outer[0].size() == 1);
        assert(outer[1].size() == 1);
    }

    // Make sure vector::erase works with move-only types
    {
        // When non-trivial
        {
            bv::bidirectional_vector<MoveOnly, Allocator<MoveOnly>> v;
            v.emplace_back(1);
            v.emplace_back(2);
            v.emplace_back(3);
            v.erase(v.begin(), v.begin() + 2);
            assert(v.size() == 1);
            assert(v[0] == MoveOnly(3));
        }
        // When trivial
        {
            bv::bidirectional_vector<TrivialMoveOnly,
                Allocator<TrivialMoveOnly>>
                v;
            v.emplace_back(1);
            v.emplace_back(2);
            v.emplace_back(3);
            v.erase(v.begin(), v.begin() + 2);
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
constexpr void test_front_erase() {
    // Multiple scenarios
    // Erasing frontend only, [v.begin(), v.contiguous_split())
    // 3 scenarios:
    //   1. backend.size() > distance erased
    //   2. backend.size() < distance erased (fully dewrapped case)
    //   3. backend.size() == distance erased (exactly dewrapped case)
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
            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = backend.size() - 1;
            {
                // TODO what's a portable way to set this up?
                assert(!backend.empty()); // backend not empty
                assert(v.cbegin() + erased <
                    v.ccontiguous_split()); // only frontend erased
            }
            v.erase(v.cbegin(), v.cbegin() + erased);
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.ccontiguous_split() !=
                v.cend()); // There is still elements in the backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.append_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
    {
        // #2
        {
            Vector v(long_range.begin() + 3, long_range.end());
            v.insert(v.rend(), long_range.begin(), long_range.begin() + 3);
            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = backend.size() + 1;
            {
                // TODO what's a portable way to set this up?
                assert(!frontend.empty() && !backend.empty());
                assert(frontend.size() > backend.size()); // backend not empty
                assert(v.cbegin() + erased <
                    v.ccontiguous_split()); // only frontend erased
            }
            v.erase(v.cbegin(), v.cbegin() + erased);
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.ccontiguous_split() ==
                v.cend()); // There are no more elements in the backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.append_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
    {
        // #3
        {
            Vector v(long_range.begin() + 3, long_range.end());
            v.insert(v.rend(), long_range.begin(), long_range.begin() + 3);
            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = backend.size();
            {
                // TODO what's a portable way to set this up?
                assert(!frontend.empty() && !backend.empty());
                assert(frontend.size() > backend.size()); // backend not empty
                assert(v.cbegin() + erased <
                    v.ccontiguous_split()); // only frontend erased
            }
            v.erase(v.cbegin(), v.cbegin() + erased);
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.ccontiguous_split() ==
                v.cend()); // There are no more elements in the backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.append_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
}

template <template <class> class Allocator>
constexpr void test_back_erase() {
    // Multiple scenarios
    // Erasing backend only, [v.contiguous_split(), v.end())
    // 2 scenarios:
    //   1. backend.size() < distance erased
    //   2. backend.size() == distance erased (exactly dewrapped case)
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
            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = backend.size() - 1;
            {
                // TODO what's a portable way to set this up?
                assert(backend.size() > 1); // backend not empty
            }
            v.erase(v.cend() - erased, v.cend());
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.ccontiguous_split() !=
                v.cend()); // There is still elements in the backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.append_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
    {
        // #2
        {
            Vector v(long_range.begin(), long_range.end());
            auto const [frontend, backend] = v.contiguous_partition();
            auto const erased = backend.size();
            {
                // TODO what's a portable way to set this up?
                assert(!backend.empty());
            }
            v.erase(v.cend() - erased, v.cend());
            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.ccontiguous_split() ==
                v.cend()); // There are no more elements in the backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.append_range(long_range);
            assert(v.size() == 2 * long_range_size - erased);
            assert(v.size() == live_count);
        }
    }
}

template <template <class> class Allocator>
constexpr void test_multisegmented_erase() {
    // Multiple scenarios
    // Erasing an interval that cross both frontend and backend, [a, b) where a
    // < v.contiguous_split() && b > v.contiguous_split() 3 scenarios:
    //   1. erased distance in the frontend > relocated elements (fully
    //   dewrapped case)
    //   2. erased distance in the frontend == relocated elements (exactly
    //   dewrapped case)
    //   3. erased distance in the frontend < relocated elements (backend will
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
                if (backend.size() > 2 && frontend.size() > backend.size()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            // In case the implementation doesn't support this
            assert(backend.size() > 2 && frontend.size() > backend.size());
            auto const relocated = backend.size() / 2;
            auto const erase_end = v.cend() - relocated;
            assert(frontend.size() >= relocated + 1);
            auto const erase_begin = v.ccontiguous_split() - relocated - 1;
            auto const erased = erase_end - erase_begin;
            v.erase(erase_begin, erase_end);

            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.ccontiguous_split() ==
                v.cend()); // No more elements in backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.append_range(long_range);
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
                if (backend.size() > 2 && frontend.size() > backend.size()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            // In case the implementation doesn't support this
            assert(backend.size() > 2 && frontend.size() > backend.size());
            auto const relocated = backend.size() / 2;
            auto const erase_end = v.cend() - relocated;
            assert(frontend.size() >= relocated);
            auto const erase_begin = v.ccontiguous_split() - relocated;
            auto const erased = erase_end - erase_begin;
            v.erase(erase_begin, erase_end);

            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.ccontiguous_split() ==
                v.cend()); // No more elements in backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.append_range(long_range);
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
                if (frontend.size() > 2 && backend.size() > frontend.size()) {
                    break;
                }
                v.clear();
                v.insert(v.rend(), long_range.begin(), long_range.end());
            }
            auto const [frontend, backend] = v.contiguous_partition();
            // In case the implementation doesn't support this
            assert(frontend.size() > 2 && backend.size() > frontend.size());
            auto const relocated = backend.size() / 2;
            auto const erase_end = v.cend() - relocated;
            assert(frontend.size() >= relocated);
            auto const erase_begin = v.ccontiguous_split() - 1;
            auto const erased = erase_end - erase_begin;
            v.erase(erase_begin, erase_end);

            assert(v.size() == long_range_size - erased);
            assert(live_count == v.size());
            assert(v.ccontiguous_split() !=
                v.cend()); // Remaining elements in backend
            {
                // ensure all elements reachable and accessible
                Vector const copy(v);
                assert(v.size() == copy.size());
                assert(copy.size() + v.size());
            }
            // Ensure end of the buffer is still usable
            v.append_range(long_range);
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
        v.erase(v.begin(), --v.end());
        assert(v.size() == 1);
        v.erase(v.begin(), v.end());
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
            v.push_back(i % 2 == 0 ? short_string : long_string);
        }

        bv::bidirectional_vector<std::string> original = v;

        auto it = v.erase(v.cbegin() + 2, v.cbegin() + 8);
        assert(v.size() == 4);
        assert(v[0] == original[0]);
        assert(v[1] == original[1]);
        assert(v[2] == original[8]);
        assert(v[3] == original[9]);
        assert(it == v.begin() + 2);
    }

    // Make sure we satisfy the complexity requirement in terms of the number of
    // times the assignment operator is called.
    {
        Tracker tracker;
        bv::bidirectional_vector<TrackedAssignment> v;

        // Set up the vector with 5 elements.
        for (int i = 0; i != 5; ++i) {
            v.emplace_back(&tracker);
        }
        assert(tracker.copy_assignments == 0);
        assert(tracker.move_assignments == 0);

        // Erase elements [1] and [2] from it. Elements [3] [4] should be
        // shifted, so we should see 2 move assignments (and nothing else).
        v.erase(v.begin() + 1, v.begin() + 3);
        assert(v.size() == 3);
        assert(tracker.copy_assignments == 0);
        assert(tracker.move_assignments == 2);
    }

    return 0;
}
