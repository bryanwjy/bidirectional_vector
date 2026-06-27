// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef MOVEONLY_H
#define MOVEONLY_H

#include <cstddef>
#include <functional>

class MoveOnly {
    int data_;

public:
    constexpr MoveOnly(int data = 1) : data_(data) {}

    MoveOnly(MoveOnly const&) = delete;
    MoveOnly& operator=(MoveOnly const&) = delete;

    constexpr MoveOnly(MoveOnly&& x) noexcept : data_(x.data_) { x.data_ = 0; }
    constexpr MoveOnly& operator=(MoveOnly&& x) {
        data_ = x.data_;
        x.data_ = 0;
        return *this;
    }

    constexpr int get() const { return data_; }

    friend constexpr bool operator==(MoveOnly const& x, MoveOnly const& y) {
        return x.data_ == y.data_;
    }
    friend constexpr bool operator!=(MoveOnly const& x, MoveOnly const& y) {
        return x.data_ != y.data_;
    }
    friend constexpr bool operator<(MoveOnly const& x, MoveOnly const& y) {
        return x.data_ < y.data_;
    }
    friend constexpr bool operator<=(MoveOnly const& x, MoveOnly const& y) {
        return x.data_ <= y.data_;
    }
    friend constexpr bool operator>(MoveOnly const& x, MoveOnly const& y) {
        return x.data_ > y.data_;
    }
    friend constexpr bool operator>=(MoveOnly const& x, MoveOnly const& y) {
        return x.data_ >= y.data_;
    }

    friend constexpr auto operator<=>(
        MoveOnly const&, MoveOnly const&) = default;

    constexpr MoveOnly operator+(MoveOnly const& x) const {
        return MoveOnly(data_ + x.data_);
    }
    constexpr MoveOnly operator*(MoveOnly const& x) const {
        return MoveOnly(data_ * x.data_);
    }

    template <class T>
    friend void operator,(MoveOnly const&, T) = delete;

    template <class T>
    friend void operator,(T, MoveOnly const&) = delete;
};

template <>
struct std::hash<MoveOnly> {
    typedef MoveOnly argument_type;
    typedef std::size_t result_type;
    constexpr std::size_t operator()(MoveOnly const& x) const {
        return static_cast<size_t>(x.get());
    }
};

class TrivialMoveOnly {
    int data_;

public:
    constexpr TrivialMoveOnly(int data = 1) : data_(data) {}

    TrivialMoveOnly(TrivialMoveOnly const&) = delete;
    TrivialMoveOnly& operator=(TrivialMoveOnly const&) = delete;

    TrivialMoveOnly(TrivialMoveOnly&&) = default;
    TrivialMoveOnly& operator=(TrivialMoveOnly&&) = default;

    constexpr int get() const { return data_; }

    friend constexpr bool operator==(
        TrivialMoveOnly const& x, TrivialMoveOnly const& y) {
        return x.data_ == y.data_;
    }
    friend constexpr bool operator!=(
        TrivialMoveOnly const& x, TrivialMoveOnly const& y) {
        return x.data_ != y.data_;
    }
    friend constexpr bool operator<(
        TrivialMoveOnly const& x, TrivialMoveOnly const& y) {
        return x.data_ < y.data_;
    }
    friend constexpr bool operator<=(
        TrivialMoveOnly const& x, TrivialMoveOnly const& y) {
        return x.data_ <= y.data_;
    }
    friend constexpr bool operator>(
        TrivialMoveOnly const& x, TrivialMoveOnly const& y) {
        return x.data_ > y.data_;
    }
    friend constexpr bool operator>=(
        TrivialMoveOnly const& x, TrivialMoveOnly const& y) {
        return x.data_ >= y.data_;
    }

    friend constexpr auto operator<=>(
        TrivialMoveOnly const&, TrivialMoveOnly const&) = default;

    constexpr TrivialMoveOnly operator+(TrivialMoveOnly const& x) const {
        return TrivialMoveOnly(data_ + x.data_);
    }
    constexpr TrivialMoveOnly operator*(TrivialMoveOnly const& x) const {
        return TrivialMoveOnly(data_ * x.data_);
    }

    template <class T>
    friend void operator,(TrivialMoveOnly const&, T) = delete;

    template <class T>
    friend void operator,(T, TrivialMoveOnly const&) = delete;
};

template <>
struct std::hash<TrivialMoveOnly> {
    typedef TrivialMoveOnly argument_type;
    typedef std::size_t result_type;
    constexpr std::size_t operator()(TrivialMoveOnly const& x) const {
        return static_cast<size_t>(x.get());
    }
};

#endif // MOVEONLY_H
