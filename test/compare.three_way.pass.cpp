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
#include "test_container_comparisons.h"

#include <cassert>

int main(int, char**) {
    assert(test_sequence_container_spaceship<bv::bidirectional_vector>());
    static_assert(
        test_sequence_container_spaceship<bv::bidirectional_vector>());
    return 0;
}
