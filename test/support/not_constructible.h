// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef NOTCONSTRUCTIBLE_H
#define NOTCONSTRUCTIBLE_H

#include <functional>

class NotConstructible {
    NotConstructible(NotConstructible const&);
    NotConstructible& operator=(NotConstructible const&);

public:
};

inline bool operator==(NotConstructible const&, NotConstructible const&) {
    return true;
}

template <>
struct std::hash<NotConstructible> {
    typedef NotConstructible argument_type;
    typedef std::size_t result_type;

    std::size_t operator()(NotConstructible const&) const { return 0; }
};

#endif // NOTCONSTRUCTIBLE_H
