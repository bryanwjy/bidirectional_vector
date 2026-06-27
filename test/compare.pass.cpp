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
#include "test_comparisons.h"

#include <cassert>

constexpr bool test() {
    {
        bv::bidirectional_vector<int> const c1, c2;
        assert(testComparisons(c1, c2, true, false));
    }
    {
        bv::bidirectional_vector<int> const c1(1, 1), c2(1, 2);
        assert(testComparisons(c1, c2, false, true));
    }
    {
        bv::bidirectional_vector<int> const c1, c2(1, 2);
        assert(testComparisons(c1, c2, false, true));
    }
    {
        int items1[3] = {1, 2, 1};
        int items2[3] = {1, 2, 2};
        bv::bidirectional_vector<int> const c1(items1, items1 + 3);
        bv::bidirectional_vector<int> const c2(items2, items2 + 3);
        assert(testComparisons(c1, c2, false, true));
    }
    {
        int items1[3] = {3, 2, 3};
        int items2[3] = {3, 1, 3};
        bv::bidirectional_vector<int> const c1(items1, items1 + 3);
        bv::bidirectional_vector<int> const c2(items2, items2 + 3);

        assert(testComparisons(c1, c2, false, false));
    }
    {
        int items1[2] = {1, 2};
        int items2[3] = {1, 2, 0};
        bv::bidirectional_vector<int> const c1(items1, items1 + 2);
        bv::bidirectional_vector<int> const c2(items2, items2 + 3);
        assert(testComparisons(c1, c2, false, true));
    }
    {
        int items1[3] = {1, 2, 0};
        bv::bidirectional_vector<int> const c1(items1, items1 + 3);
        bv::bidirectional_vector<int> const c2(1, 3);
        assert(testComparisons(c1, c2, false, true));
    }
    {
        bv::bidirectional_vector<LessAndEqComp> const c1, c2;
        assert(testComparisons(c1, c2, true, false));
    }
    {
        bv::bidirectional_vector<LessAndEqComp> const c1(1u, LessAndEqComp(1));
        bv::bidirectional_vector<LessAndEqComp> const c2(1u, LessAndEqComp(1));
        assert(testComparisons(c1, c2, true, false));
    }
    {
        bv::bidirectional_vector<LessAndEqComp> const c1(1, LessAndEqComp(1));
        bv::bidirectional_vector<LessAndEqComp> const c2(1, LessAndEqComp(2));
        assert(testComparisons(c1, c2, false, true));
    }
    {
        bv::bidirectional_vector<LessAndEqComp> const c1;
        bv::bidirectional_vector<LessAndEqComp> const c2(1, LessAndEqComp(2));
        assert(testComparisons(c1, c2, false, true));
    }
    {
        LessAndEqComp items1[3] = {
            LessAndEqComp(1), LessAndEqComp(2), LessAndEqComp(2)};
        LessAndEqComp items2[3] = {
            LessAndEqComp(1), LessAndEqComp(2), LessAndEqComp(1)};
        bv::bidirectional_vector<LessAndEqComp> const c1(items1, items1 + 3);
        bv::bidirectional_vector<LessAndEqComp> const c2(items2, items2 + 3);
        assert(testComparisons(c1, c2, false, false));
    }
    {
        LessAndEqComp items1[3] = {
            LessAndEqComp(3), LessAndEqComp(3), LessAndEqComp(3)};
        LessAndEqComp items2[3] = {
            LessAndEqComp(3), LessAndEqComp(2), LessAndEqComp(3)};
        bv::bidirectional_vector<LessAndEqComp> const c1(items1, items1 + 3);
        bv::bidirectional_vector<LessAndEqComp> const c2(items2, items2 + 3);
        assert(testComparisons(c1, c2, false, false));
    }
    {
        LessAndEqComp items1[2] = {LessAndEqComp(1), LessAndEqComp(2)};
        LessAndEqComp items2[3] = {
            LessAndEqComp(1), LessAndEqComp(2), LessAndEqComp(0)};
        bv::bidirectional_vector<LessAndEqComp> const c1(items1, items1 + 2);
        bv::bidirectional_vector<LessAndEqComp> const c2(items2, items2 + 3);
        assert(testComparisons(c1, c2, false, true));
    }
    {
        LessAndEqComp items1[3] = {
            LessAndEqComp(1), LessAndEqComp(2), LessAndEqComp(0)};
        bv::bidirectional_vector<LessAndEqComp> const c1(items1, items1 + 3);
        bv::bidirectional_vector<LessAndEqComp> const c2(1, LessAndEqComp(3));
        assert(testComparisons(c1, c2, false, true));
    }
    {
        assert((bv::bidirectional_vector<int>() ==
            bv::bidirectional_vector<int>()));
        assert(!(bv::bidirectional_vector<int>() !=
            bv::bidirectional_vector<int>()));
        assert(!(
            bv::bidirectional_vector<int>() < bv::bidirectional_vector<int>()));
        assert((bv::bidirectional_vector<int>() <=
            bv::bidirectional_vector<int>()));
        assert(!(
            bv::bidirectional_vector<int>() > bv::bidirectional_vector<int>()));
        assert((bv::bidirectional_vector<int>() >=
            bv::bidirectional_vector<int>()));
    }

    return true;
}

int main(int, char**) {
    test();
    static_assert(test());

    return 0;
}
