// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

#pragma once

#define ASSERT_SAME_TYPE(...) static_assert(std::same_as<__VA_ARGS__>)

#define ASSERT_NOEXCEPT(...) static_assert(noexcept(__VA_ARGS__));

#define ASSERT_NOT_NOEXCEPT(...) static_assert(!noexcept(__VA_ARGS__));

#ifdef _LIBCPP_VERSION
#  define LIBCPP_STATIC_ASSERT(...) static_assert(__VA_ARGS__)
#else
#  define LIBCPP_STATIC_ASSERT(...) static_assert(true, "")
#endif
