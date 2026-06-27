// Copyright 2026 Bryan Wong
// Adapted from the libc++ test suite

//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef MIN_ALLOCATOR_H
#define MIN_ALLOCATOR_H

#include "static_asserts.h" // IWYU pragma: export

#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <memory>
#include <new>
#include <type_traits>

template <class Tp>
inline Tp const& DoNotOptimize(Tp const& value) {
    // The `m` constraint is invalid in the AMDGPU backend.
#if defined(__AMDGPU__) || defined(__NVPTX__)
    asm volatile("" : : "r"(value) : "memory");
#else
    asm volatile("" : : "r,m"(value) : "memory");
#endif
    return value;
}

template <class Tp>
inline Tp& DoNotOptimize(Tp& value) {
    // The `m` and `r` output constraint is invalid in the AMDGPU backend as
    // well as i8 / i1 arguments, so we just capture the pointer instead.
#if defined(__AMDGPU__)
    Tp* tmp = &value;
    asm volatile("" : "+v"(tmp) : : "memory");
#elif defined(__clang__)
    asm volatile("" : "+r,m"(value) : : "memory");
#else
    asm volatile("" : "+m,r"(value) : : "memory");
#endif
    return value;
}

template <class T>
class bare_allocator {
public:
    typedef T value_type;

    bare_allocator() noexcept {}

    template <class U>
    bare_allocator(bare_allocator<U>) noexcept {}

    T* allocate(std::size_t n) {
        return static_cast<T*>(::operator new(n * sizeof(T)));
    }

    void deallocate(T* p, std::size_t) {
        return ::operator delete(static_cast<void*>(p));
    }

    friend bool operator==(bare_allocator, bare_allocator) { return true; }
    friend bool operator!=(bare_allocator x, bare_allocator y) {
        return !(x == y);
    }
};

template <class T>
class no_default_allocator {
    no_default_allocator() = delete;
    struct construct_tag {};
    constexpr explicit no_default_allocator(construct_tag) {}

public:
    constexpr static no_default_allocator create() {
        construct_tag tag;
        return no_default_allocator(tag);
    }

public:
    typedef T value_type;

    template <class U>
    constexpr no_default_allocator(no_default_allocator<U>) noexcept {}

    constexpr T* allocate(std::size_t n) {
        return static_cast<T*>(std::allocator<T>().allocate(n));
    }

    constexpr void deallocate(T* p, std::size_t n) {
        std::allocator<T>().deallocate(p, n);
    }

    friend constexpr bool operator==(
        no_default_allocator, no_default_allocator) {
        return true;
    }
    friend constexpr bool operator!=(
        no_default_allocator x, no_default_allocator y) {
        return !(x == y);
    }
};

struct malloc_allocator_base {
    static inline std::size_t outstanding_bytes = 0;
    static inline std::size_t alloc_count = 0;
    static inline std::size_t dealloc_count = 0;
    static inline bool disable_default_constructor = false;

    static std::size_t outstanding_alloc() {
        assert(alloc_count >= dealloc_count);
        return (alloc_count - dealloc_count);
    }

    static void reset() {
        assert(outstanding_alloc() == 0);
        disable_default_constructor = false;
        outstanding_bytes = 0;
        alloc_count = 0;
        dealloc_count = 0;
    }
};

template <class T>
class malloc_allocator : public malloc_allocator_base {
public:
    typedef T value_type;

    malloc_allocator() noexcept { assert(!disable_default_constructor); }

    template <class U>
    malloc_allocator(malloc_allocator<U>) noexcept {}

    T* allocate(std::size_t n) {
        std::size_t const nbytes = n * sizeof(T);
        ++alloc_count;
        outstanding_bytes += nbytes;
        return static_cast<T*>(std::malloc(nbytes));
    }

    void deallocate(T* p, std::size_t n) {
        std::size_t const nbytes = n * sizeof(T);
        ++dealloc_count;
        outstanding_bytes -= nbytes;
        std::free(static_cast<void*>(p));
    }

    friend bool operator==(malloc_allocator, malloc_allocator) { return true; }
    friend bool operator!=(malloc_allocator x, malloc_allocator y) {
        return !(x == y);
    }
};

template <class T>
struct cpp03_allocator : bare_allocator<T> {
    typedef T value_type;
    typedef value_type* pointer;

    static bool construct_called;

    // Returned value is not used but it's not prohibited.
    pointer construct(pointer p, value_type const& val) {
        ::new (p) value_type(val);
        construct_called = true;
        return p;
    }

    std::size_t max_size() const { return UINT_MAX / sizeof(T); }
};
template <class T>
bool cpp03_allocator<T>::construct_called = false;

template <class T>
struct cpp03_overload_allocator : bare_allocator<T> {
    typedef T value_type;
    typedef value_type* pointer;

    static bool construct_called;

    void construct(pointer p, value_type const& val) {
        construct(p, val, std::is_class<T>());
    }
    void construct(pointer p, value_type const& val, std::true_type) {
        ::new (p) value_type(val);
        construct_called = true;
    }
    void construct(pointer p, value_type const& val, std::false_type) {
        ::new (p) value_type(val);
        construct_called = true;
    }

    std::size_t max_size() const { return UINT_MAX / sizeof(T); }
};
template <class T>
bool cpp03_overload_allocator<T>::construct_called = false;

template <class T, class = std::integral_constant<std::size_t, 0>>
class min_pointer;
template <class T, class ID>
class min_pointer<T const, ID>;
template <class ID>
class min_pointer<void, ID>;
template <class ID>
class min_pointer<void const, ID>;
template <class T>
class min_allocator;

template <class ID>
class min_pointer<void const, ID> {
    void const* ptr_;

public:
    min_pointer() noexcept = default;
    min_pointer(std::nullptr_t) noexcept : ptr_(nullptr) {}
    template <class T>
    min_pointer(min_pointer<T, ID> p) noexcept : ptr_(p.ptr_) {}

    explicit operator bool() const { return ptr_ != nullptr; }

    friend bool operator==(min_pointer x, min_pointer y) {
        return x.ptr_ == y.ptr_;
    }
    friend bool operator!=(min_pointer x, min_pointer y) { return !(x == y); }
    template <class U, class XID>
    friend class min_pointer;
};

template <class ID>
class min_pointer<void, ID> {
    void* ptr_;

public:
    min_pointer() noexcept = default;
    constexpr min_pointer(std::nullptr_t) noexcept : ptr_(nullptr) {}
    template <class T,
        class = typename std::enable_if<!std::is_const<T>::value>::type>
    constexpr min_pointer(min_pointer<T, ID> p) noexcept : ptr_(p.ptr_) {}

    constexpr explicit operator bool() const { return ptr_ != nullptr; }

    constexpr friend bool operator==(min_pointer x, min_pointer y) {
        return x.ptr_ == y.ptr_;
    }
    constexpr friend bool operator!=(min_pointer x, min_pointer y) {
        return !(x == y);
    }
    template <class U, class XID>
    friend class min_pointer;
};

template <class T, class ID>
class min_pointer {
    T* ptr_;

    constexpr explicit min_pointer(T* p) noexcept : ptr_(p) {}

public:
    min_pointer() noexcept = default;
    constexpr min_pointer(std::nullptr_t) noexcept : ptr_(nullptr) {}
    constexpr explicit min_pointer(min_pointer<void, ID> p) noexcept
        : ptr_(static_cast<T*>(p.ptr_)) {}

    constexpr explicit operator bool() const { return ptr_ != nullptr; }

    typedef std::ptrdiff_t difference_type;
    typedef T& reference;
    typedef T* pointer;
    typedef T value_type;
    typedef std::random_access_iterator_tag iterator_category;

    constexpr reference operator*() const { return *ptr_; }
    constexpr pointer operator->() const { return ptr_; }

    constexpr min_pointer& operator++() {
        ++ptr_;
        return *this;
    }
    constexpr min_pointer operator++(int) {
        min_pointer tmp(*this);
        ++ptr_;
        return tmp;
    }

    constexpr min_pointer& operator--() {
        --ptr_;
        return *this;
    }
    constexpr min_pointer operator--(int) {
        min_pointer tmp(*this);
        --ptr_;
        return tmp;
    }

    constexpr min_pointer& operator+=(difference_type n) {
        ptr_ += n;
        return *this;
    }
    constexpr min_pointer& operator-=(difference_type n) {
        ptr_ -= n;
        return *this;
    }

    constexpr min_pointer operator+(difference_type n) const {
        min_pointer tmp(*this);
        tmp += n;
        return tmp;
    }

    friend constexpr min_pointer operator+(difference_type n, min_pointer x) {
        return x + n;
    }

    constexpr min_pointer operator-(difference_type n) const {
        min_pointer tmp(*this);
        tmp -= n;
        return tmp;
    }

    friend constexpr difference_type operator-(min_pointer x, min_pointer y) {
        return x.ptr_ - y.ptr_;
    }

    constexpr reference operator[](difference_type n) const { return ptr_[n]; }

    friend constexpr bool operator<(min_pointer x, min_pointer y) {
        return x.ptr_ < y.ptr_;
    }
    friend constexpr bool operator>(min_pointer x, min_pointer y) {
        return y < x;
    }
    friend constexpr bool operator<=(min_pointer x, min_pointer y) {
        return !(y < x);
    }
    friend constexpr bool operator>=(min_pointer x, min_pointer y) {
        return !(x < y);
    }

    static constexpr min_pointer pointer_to(T& t) {
        return min_pointer(std::addressof(t));
    }

    friend constexpr bool operator==(min_pointer x, min_pointer y) {
        return x.ptr_ == y.ptr_;
    }
    friend constexpr bool operator!=(min_pointer x, min_pointer y) {
        return !(x == y);
    }
    template <class U, class XID>
    friend class min_pointer;
    template <class U>
    friend class min_allocator;
};

template <class T, class ID>
class min_pointer<T const, ID> {
    T const* ptr_;

    constexpr explicit min_pointer(T const* p) : ptr_(p) {}

public:
    min_pointer() noexcept = default;
    constexpr min_pointer(std::nullptr_t) : ptr_(nullptr) {}
    constexpr min_pointer(min_pointer<T, ID> p) : ptr_(p.ptr_) {}
    constexpr explicit min_pointer(min_pointer<void const, ID> p)
        : ptr_(static_cast<T const*>(p.ptr_)) {}

    constexpr explicit operator bool() const { return ptr_ != nullptr; }

    typedef std::ptrdiff_t difference_type;
    typedef T const& reference;
    typedef T const* pointer;
    typedef T const value_type;
    typedef std::random_access_iterator_tag iterator_category;

    constexpr reference operator*() const { return *ptr_; }
    constexpr pointer operator->() const { return ptr_; }

    constexpr min_pointer& operator++() {
        ++ptr_;
        return *this;
    }
    constexpr min_pointer operator++(int) {
        min_pointer tmp(*this);
        ++ptr_;
        return tmp;
    }

    constexpr min_pointer& operator--() {
        --ptr_;
        return *this;
    }
    constexpr min_pointer operator--(int) {
        min_pointer tmp(*this);
        --ptr_;
        return tmp;
    }

    constexpr min_pointer& operator+=(difference_type n) {
        ptr_ += n;
        return *this;
    }
    constexpr min_pointer& operator-=(difference_type n) {
        ptr_ -= n;
        return *this;
    }

    constexpr min_pointer operator+(difference_type n) const {
        min_pointer tmp(*this);
        tmp += n;
        return tmp;
    }

    friend constexpr min_pointer operator+(difference_type n, min_pointer x) {
        return x + n;
    }

    constexpr min_pointer operator-(difference_type n) const {
        min_pointer tmp(*this);
        tmp -= n;
        return tmp;
    }

    friend constexpr difference_type operator-(min_pointer x, min_pointer y) {
        return x.ptr_ - y.ptr_;
    }

    constexpr reference operator[](difference_type n) const { return ptr_[n]; }

    friend constexpr bool operator<(min_pointer x, min_pointer y) {
        return x.ptr_ < y.ptr_;
    }
    friend constexpr bool operator>(min_pointer x, min_pointer y) {
        return y < x;
    }
    friend constexpr bool operator<=(min_pointer x, min_pointer y) {
        return !(y < x);
    }
    friend constexpr bool operator>=(min_pointer x, min_pointer y) {
        return !(x < y);
    }

    static constexpr min_pointer pointer_to(T const& t) {
        return min_pointer(std::addressof(t));
    }

    friend constexpr bool operator==(min_pointer x, min_pointer y) {
        return x.ptr_ == y.ptr_;
    }
    friend constexpr bool operator!=(min_pointer x, min_pointer y) {
        return x.ptr_ != y.ptr_;
    }
    friend constexpr bool operator==(min_pointer x, std::nullptr_t) {
        return x.ptr_ == nullptr;
    }
    friend constexpr bool operator!=(min_pointer x, std::nullptr_t) {
        return x.ptr_ != nullptr;
    }
    friend constexpr bool operator==(std::nullptr_t, min_pointer x) {
        return x.ptr_ == nullptr;
    }
    friend constexpr bool operator!=(std::nullptr_t, min_pointer x) {
        return x.ptr_ != nullptr;
    }
    template <class U, class XID>
    friend class min_pointer;
};

template <class T>
class min_allocator {
public:
    typedef T value_type;
    typedef min_pointer<T> pointer;

    min_allocator() = default;
    template <class U>
    constexpr min_allocator(min_allocator<U>) {}

    constexpr pointer allocate(std::size_t n) {
        return pointer(std::allocator<T>().allocate(n));
    }

    constexpr void deallocate(pointer p, std::size_t n) {
        std::allocator<T>().deallocate(p.ptr_, n);
    }

    constexpr friend bool operator==(min_allocator, min_allocator) {
        return true;
    }
    constexpr friend bool operator!=(min_allocator x, min_allocator y) {
        return !(x == y);
    }
};

template <class T>
class complete_type_allocator {
public:
    using value_type = T;

    // Make sure that value_type is a complete when min_allocator is
    // instantiated
    static_assert(alignof(value_type) != 0, "");

    constexpr complete_type_allocator() noexcept {}

    template <class U>
    constexpr explicit complete_type_allocator(
        complete_type_allocator<U>) noexcept {}

    constexpr T* allocate(std::size_t n) {
        return static_cast<T*>(std::allocator<T>().allocate(n));
    }

    constexpr void deallocate(T* p, std::size_t n) {
        std::allocator<T>().deallocate(p, n);
    }

    constexpr friend bool operator==(
        complete_type_allocator, complete_type_allocator) {
        return true;
    }
    constexpr friend bool operator!=(
        complete_type_allocator, complete_type_allocator) {
        return false;
    }
};

template <class T>
class explicit_allocator {
public:
    typedef T value_type;

    constexpr explicit_allocator() noexcept {}

    template <class U>
    constexpr explicit explicit_allocator(explicit_allocator<U>) noexcept {}

    constexpr T* allocate(std::size_t n) {
        return static_cast<T*>(std::allocator<T>().allocate(n));
    }

    constexpr void deallocate(T* p, std::size_t n) {
        std::allocator<T>().deallocate(p, n);
    }

    constexpr friend bool operator==(explicit_allocator, explicit_allocator) {
        return true;
    }
    constexpr friend bool operator!=(
        explicit_allocator x, explicit_allocator y) {
        return !(x == y);
    }
};

template <class T>
class unaligned_allocator {
public:
    static_assert(
        alignof(T) == 1, "Type T cannot be created on unaligned address (UB)");
    typedef T value_type;

    constexpr unaligned_allocator() noexcept {}

    template <class U>
    constexpr explicit unaligned_allocator(unaligned_allocator<U>) noexcept {}

    constexpr T* allocate(std::size_t n) {
        return std::allocator<T>().allocate(n + 1) + 1;
    }

    constexpr void deallocate(T* p, std::size_t n) {
        std::allocator<T>().deallocate(p - 1, n + 1);
    }

    constexpr friend bool operator==(unaligned_allocator, unaligned_allocator) {
        return true;
    }
    constexpr friend bool operator!=(
        unaligned_allocator x, unaligned_allocator y) {
        return !(x == y);
    }
};

template <class T>
class safe_allocator {
public:
    typedef T value_type;

    constexpr safe_allocator() noexcept {}

    template <class U>
    constexpr safe_allocator(safe_allocator<U>) noexcept {}

    constexpr T* allocate(std::size_t n) {
        T* memory = std::allocator<T>().allocate(n);
        if (!std::is_constant_evaluated())
            std::memset(static_cast<void*>(memory), 0, sizeof(T) * n);

        return memory;
    }

    constexpr void deallocate(T* p, std::size_t n) {
        if (!std::is_constant_evaluated())
            DoNotOptimize(std::memset(static_cast<void*>(p), 0, sizeof(T) * n));
        std::allocator<T>().deallocate(p, n);
    }

    constexpr friend bool operator==(safe_allocator, safe_allocator) {
        return true;
    }
    constexpr friend bool operator!=(safe_allocator x, safe_allocator y) {
        return !(x == y);
    }
};

template <std::size_t MaxSize, class T>
struct tiny_size_allocator {
    using value_type = T;
    using size_type = unsigned;

    template <class U>
    struct rebind {
        using other = tiny_size_allocator<MaxSize, U>;
    };

    tiny_size_allocator() = default;

    template <class U>
    constexpr tiny_size_allocator(tiny_size_allocator<MaxSize, U>) {}

    constexpr T* allocate(std::size_t n) {
        assert(n <= MaxSize);
        return std::allocator<T>().allocate(n);
    }

    constexpr void deallocate(T* ptr, std::size_t n) {
        std::allocator<T>().deallocate(ptr, n);
    }

    constexpr size_type max_size() const { return MaxSize; }

    friend bool operator==(tiny_size_allocator, tiny_size_allocator) {
        return true;
    }
    friend bool operator!=(tiny_size_allocator, tiny_size_allocator) {
        return false;
    }
};

#endif // MIN_ALLOCATOR_H
