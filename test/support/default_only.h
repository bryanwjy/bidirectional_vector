// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef DEFAULTONLY_H
#define DEFAULTONLY_H

#include <cassert>

class DefaultOnly {
    int data_;

    DefaultOnly(DefaultOnly const&);
    DefaultOnly& operator=(DefaultOnly const&);

public:
    static inline int count = 0;

    DefaultOnly() : data_(-1) { ++count; }
    ~DefaultOnly() {
        data_ = 0;
        --count;
    }

    friend bool operator==(DefaultOnly const& x, DefaultOnly const& y) {
        return x.data_ == y.data_;
    }
    friend bool operator<(DefaultOnly const& x, DefaultOnly const& y) {
        return x.data_ < y.data_;
    }
};

#endif // DEFAULTONLY_H
