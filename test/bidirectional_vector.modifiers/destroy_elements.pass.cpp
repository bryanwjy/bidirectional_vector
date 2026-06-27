// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite++

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// Ensure that all the elements in the vector are destroyed, especially when
// reallocating the internal buffer

// @bv[clang].compile-flags: -fconstexpr-steps=4000000
// @bv[msvc].compile-flags: /constexpr:steps4000000

#include "bidirectional_vector.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>

struct DestroyTracker {
    constexpr DestroyTracker(bv::bidirectional_vector<bool>& vec)
        : vec_(&vec)
        , index_(vec.size()) {
        vec.push_back(false);
    }

    constexpr DestroyTracker(DestroyTracker const& other)
        : vec_(other.vec_)
        , index_(vec_->size()) {
        vec_->push_back(false);
    }

    constexpr DestroyTracker& operator=(DestroyTracker const&) { return *this; }
    constexpr ~DestroyTracker() { (*vec_)[index_] = true; }

    bv::bidirectional_vector<bool>* vec_;
    size_t index_;
};

template <class Operation>
constexpr void test(Operation operation) {
    bv::bidirectional_vector<bool> all_destroyed;
    all_destroyed.reserve(20);

    {
        bv::bidirectional_vector<DestroyTracker> v;
        for (size_t i = 0; i != 12; ++i)
            operation(v, all_destroyed);
    }

    assert(std::all_of(
        all_destroyed.begin(), all_destroyed.end(), [](bool b) { return b; }));
}

constexpr bool test() {
    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.emplace_back(tracker);
    });
    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.push_back(tracker);
    });
    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.emplace(vec.begin(), tracker);
    });
    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.insert(vec.begin(), tracker);
    });
    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.emplace(vec.crbegin(), tracker);
    });
    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.insert(vec.crbegin(), tracker);
    });
    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.resize(vec.size() + 1, tracker);
    });

    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.insert_range(
            vec.begin(), std::array<DestroyTracker, 2>{tracker, tracker});
    });

    test([](bv::bidirectional_vector<DestroyTracker>& vec,
             bv::bidirectional_vector<bool>& tracker) {
        vec.append_range(std::array<DestroyTracker, 2>{tracker, tracker});
    });

    return true;
}

int main(int, char**) {
    test();
    static_assert(test());

    return 0;
}
