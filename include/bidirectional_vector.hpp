// MIT License

// Copyright (c) 2025 Bryan Wong

// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:

// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.

// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma once

#include <algorithm>
#include <cassert>
#include <compare>
#include <concepts>
#include <cstring>
#include <exception>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace bv {

namespace details {
constexpr auto abs(auto val) noexcept {
    // std::abs is not constexpr
    return val < 0 ? -val : val;
}

template <typename T, std::contiguous_iterator It>
requires std::is_trivially_copyable_v<T> && std::contiguous_iterator<It> &&
    std::same_as<std::iter_value_t<It>, T> &&
    std::is_trivially_constructible_v<T, std::iter_reference_t<It>> &&
    std::same_as<
        std::remove_const_t<std::remove_reference_t<std::iter_reference_t<It>>>,
        T>
auto to_initialization_src_address(It const& first) noexcept {
    return std::to_address(first);
}

template <typename T, std::contiguous_iterator It>
requires std::is_trivially_copyable_v<T> && std::contiguous_iterator<It> &&
    std::same_as<std::iter_value_t<It>, T> &&
    std::is_trivially_assignable_v<T, std::iter_reference_t<It>> &&
    std::same_as<
        std::remove_const_t<std::remove_reference_t<std::iter_reference_t<It>>>,
        T>
auto to_assignment_src_address(It const& first) noexcept {
    return std::to_address(first);
}

template <typename T, std::contiguous_iterator It>
requires std::is_trivially_copyable_v<T> && std::contiguous_iterator<It> &&
    std::same_as<std::iter_value_t<It>, T> &&
    std::is_trivially_constructible_v<T,
        std::iter_reference_t<std::move_iterator<It>>> &&
    std::same_as<std::remove_reference_t<std::iter_reference_t<It>>, T>
auto to_initialization_src_address(
    std::move_iterator<It> const& first) noexcept {
    return std::to_address(first.base());
}

template <typename T, std::contiguous_iterator It>
requires std::is_trivially_copyable_v<T> && std::contiguous_iterator<It> &&
    std::same_as<std::iter_value_t<It>, T> &&
    std::is_reference_v<std::iter_reference_t<std::move_iterator<It>>> &&
    std::is_trivially_assignable_v<T,
        std::iter_reference_t<std::move_iterator<It>>> &&
    std::same_as<std::remove_reference_t<std::iter_reference_t<It>>, T>
auto to_assignment_src_address(std::move_iterator<It> const& first) noexcept {
    return std::to_address(first.base());
}

template <std::contiguous_iterator It>
constexpr void swap_ranges(It first, It last, It first2) noexcept(
    std::is_nothrow_move_constructible_v<std::iter_value_t<It>> &&
    std::is_nothrow_move_assignable_v<std::iter_value_t<It>> &&
    std::is_nothrow_swappable_v<std::iter_value_t<It>>) {
    for (; first != last; ++first, ++first2) {
        std::ranges::iter_swap(first, first2);
    }
}

template <std::contiguous_iterator It>
constexpr void rotate(It first, It middle, It last) noexcept(
    std::is_nothrow_move_constructible_v<std::iter_value_t<It>> &&
    std::is_nothrow_move_assignable_v<std::iter_value_t<It>> &&
    std::is_nothrow_swappable_v<std::iter_value_t<It>>) {
    if (first == middle || last == middle) {
        return;
    }

    auto const frontend_sz = std::ranges::distance(first, middle);
    auto const backend_sz = std::ranges::distance(middle, last);
    if (auto const cmp = frontend_sz <=> backend_sz; cmp == 0) {
        details::swap_ranges(first, middle, middle);
    } else {
        auto const fpb = first + backend_sz;
        auto const lmf = last - frontend_sz;

        auto const sfirst1 = cmp > 0 ? first : lmf;
        auto const slast1 = cmp > 0 ? fpb : last;
        auto const sfirst2 = cmp > 0 ? middle : first;
        details::swap_ranges(sfirst1, slast1, sfirst2);

        auto const rfirst = cmp > 0 ? fpb : first;
        auto const rlast = cmp > 0 ? last : lmf;
        details::rotate(rfirst, middle, rlast);
    }
}

template <std::contiguous_iterator It>
constexpr auto
shift_left(It first, It last, std::iter_difference_t<It> count) noexcept(
    std::is_nothrow_move_assignable_v<std::iter_value_t<It>>) {
#if defined(__clang_major__) && __clang_major__ <= 14
    if (count == 0) {
        return std::span{first, last};
    }

    auto mid = first + std::min(std::ranges::distance(first, last), count);
    if (mid == last) {
        return std::span{first, first};
    }

    return std::span{first,
        std::ranges::move(std::move(mid), std::move(last), std::move(first))
            .out};
#else
    if (count == 0) {
        return std::ranges::subrange{first, std::ranges::next(first, last)};
    }

    auto mid = std::ranges::next(first, count, last);
    if (mid == last) {
        return std::ranges::subrange{first, first};
    }

    return std::ranges::subrange{first,
        std::ranges::move(std::move(mid), std::move(last), std::move(first))
            .out};
#endif
}

template <std::contiguous_iterator It>
constexpr auto
shift_right(It first, It last, std::iter_difference_t<It> count) noexcept(
    std::is_nothrow_move_assignable_v<std::iter_value_t<It>>) {
#if defined(__clang_major__) && __clang_major__ <= 14
    if (count == 0) {
        return std::span{first, last};
    }

    auto mid = last - std::min(std::ranges::distance(first, last), count);
    if (mid == first) {
        return std::span{last, last};
    }

    return std::span{std::ranges::move_backward(
                         std::move(first), std::move(mid), std::move(last))
                         .out,
        last};
#else
    if (count == 0) {
        return std::ranges::subrange{first, std::ranges::next(first, last)};
    }

    auto mid = std::ranges::next(last, -count, first);
    if (mid == first) {
        return std::ranges::subrange{last, last};
    }

    return std::ranges::subrange{std::ranges::move_backward(std::move(first),
                                     std::move(mid), std::move(last))
                                     .out,
        last};
#endif
}

template <std::ranges::contiguous_range R>
constexpr auto
shift_left(R&& range, std::ranges::range_difference_t<R> count) noexcept(
    std::is_nothrow_move_assignable_v<std::ranges::range_value_t<R>>) {
    return ::bv::details::shift_left(
        std::ranges::begin(range), std::ranges::end(range), count);
}

template <std::ranges::contiguous_range R>
constexpr auto
shift_right(R&& range, std::ranges::range_difference_t<R> count) noexcept(
    std::is_nothrow_move_assignable_v<std::ranges::range_value_t<R>>) {
    return ::bv::details::shift_right(
        std::ranges::begin(range), std::ranges::end(range), count);
}

template <typename Alloc, typename T>
concept container_allocator_for = requires {
    typename Alloc::value_type;
    requires std::same_as<typename Alloc::value_type, T>;
};

template <typename F>
struct on_scope_failed {
    template <typename U>
    constexpr on_scope_failed(U&& func) noexcept
        : func_(std::forward<U>(func))
        , checkpoint_(
              std::is_constant_evaluated() ? 0 : std::uncaught_exceptions()) {}

    constexpr void release() noexcept {
        checkpoint_ = std::numeric_limits<int>::max();
    }

    constexpr ~on_scope_failed() noexcept {
        if (!std::is_constant_evaluated()) {
            if (std::uncaught_exceptions() > checkpoint_) {
                std::invoke(func_);
            }
        }
    }

    F func_;
    int checkpoint_;
};

template <typename T, typename Alloc>
concept destructible_with =
    container_allocator_for<Alloc, T> && requires(T* ptr, Alloc alloc) {
        std::allocator_traits<Alloc>::destroy(alloc, ptr);
    };

template <typename T, typename Alloc>
concept move_insertable_with =
    destructible_with<T, Alloc> && requires(T* dst, T&& src, Alloc alloc) {
        std::allocator_traits<Alloc>::construct(alloc, dst, std::move(src));
    };

template <typename T, typename Alloc>
concept copy_insertable_with = move_insertable_with<T, Alloc> &&
    requires(T* dst, T const& src, Alloc alloc) {
        std::allocator_traits<Alloc>::construct(alloc, dst, src);
    };

template <typename T, typename Alloc, typename F, typename... Args>
concept generatable_with =
    destructible_with<T, Alloc> && std::invocable<F, Args...> &&
    requires(T* dst, Alloc alloc, F&& func, Args&&... args) {
        ::new (dst)
            T(std::invoke(std::forward<F>(func), std::forward<Args>(args)...));
    };

template <typename Alloc, typename T, typename... Args>
concept emplace_constructible_with = destructible_with<T, Alloc> &&
    requires(T* dst, Alloc alloc, Args&&... args) {
        std::allocator_traits<Alloc>::construct(
            alloc, dst, std::forward<Args>(args)...);
    };

inline constexpr struct scope_failed_t {
    explicit constexpr scope_failed_t() noexcept = default;
    template <typename F>
    constexpr auto operator->*(F&& func) const noexcept {
        return on_scope_failed<std::decay_t<F>>(std::forward<F>(func));
    }
} scope_failed{};

#define BV_SCOPE_VAR_CONCAT(X, ...) \
    BV_SCOPE_VAR_PRIMITIVE_CONCAT(X, __VA_ARGS__)
#define BV_SCOPE_VAR_PRIMITIVE_CONCAT(X, ...) X##__VA_ARGS__
#define BV_ON_SCOPE_FAILED                                                \
    [[maybe_unused]] auto const BV_SCOPE_VAR_CONCAT(scope, __COUNTER__) = \
        ::bv::details::scope_failed->*[&]()
// Defined to not break syntax highlights
#define __BV_UNUSED \
    {}
#undef __BV_UNUSED
} // namespace details
#ifdef __clang__
#  define BV_LIFETIMEBOUND [[clang::lifetimebound]]
#  define BV_REINITIALIZES [[clang::reinitializes]]
#else
#  define BV_LIFETIMEBOUND
#  define BV_REINITIALIZES
#endif
/**
 * Bidirectional vector that internally wraps around similar to a circular
 * buffer
 */
template <typename T,
    details::container_allocator_for<T> Alloc = std::allocator<T>>
class bidirectional_vector {
    static_assert(std::same_as<T, std::decay_t<T>>,
        "Only unqualified value types allowed");
    using alloc_traits = std::allocator_traits<Alloc>;
    template <bool IsConst>
    class iterator_t;
    template <bool IsConst>
    class reverse_iterator_t;
    static constexpr struct construct_allocated_t {
        explicit constexpr construct_allocated_t() noexcept = default;
    } construct_allocated{};

public:
    using allocator_type = Alloc;
    using value_type = T;
    using size_type = typename std::allocator_traits<Alloc>::size_type;
    using difference_type =
        typename std::allocator_traits<Alloc>::difference_type;
    static_assert(std::is_signed_v<difference_type>);
    using pointer = typename std::allocator_traits<Alloc>::pointer;
    using const_pointer = typename std::allocator_traits<Alloc>::const_pointer;
    using reference = value_type&;
    using const_reference = value_type const&;
    using iterator = iterator_t<false>;
    using const_iterator = iterator_t<true>;
    using reverse_iterator = reverse_iterator_t<false>;
    using const_reverse_iterator = reverse_iterator_t<true>;

    constexpr ~bidirectional_vector() noexcept { destroy(); }

    constexpr bidirectional_vector() noexcept(
        std::is_nothrow_default_constructible_v<allocator_type>)
    requires std::default_initializable<allocator_type>
        : data_()
        , data_end_()
        , front_()
        , tail_{
              .back = pointer(),
              .allocator = allocator_type(),
          } {}

    explicit constexpr bidirectional_vector(
        allocator_type const& alloc) noexcept(std::
            is_nothrow_copy_constructible_v<allocator_type>)
        : data_()
        , data_end_()
        , front_()
        , tail_{
              .back = pointer(),
              .allocator = alloc,
          } {}

    explicit constexpr bidirectional_vector(
        size_type capacity, allocator_type const& alloc = allocator_type())
        : bidirectional_vector(construct_allocated, capacity + 1, alloc) {
        BV_ON_SCOPE_FAILED {
            destroy();
        };
        uninitialized_append(capacity);
    }

    constexpr bidirectional_vector(size_type capacity, const_reference value,
        allocator_type const& alloc = allocator_type())
        : bidirectional_vector(construct_allocated, capacity + 1, alloc) {
        BV_ON_SCOPE_FAILED {
            destroy();
        };
        resize(capacity, value);
    }

    template <std::input_iterator It>
    requires std::constructible_from<T, std::iter_reference_t<It>>
    constexpr bidirectional_vector(
        It first, It last, allocator_type const& alloc = allocator_type())
        : bidirectional_vector(alloc) {
        BV_ON_SCOPE_FAILED {
            destroy();
        };
        append(first, last);
    }

    template <std::forward_iterator It>
    requires std::constructible_from<T, std::iter_reference_t<It>>
    constexpr bidirectional_vector(
        It first, It last, allocator_type const& alloc = allocator_type())
        : bidirectional_vector(construct_allocated,
              static_cast<size_type>(std::ranges::distance(first, last)) + 1,
              alloc) {
        BV_ON_SCOPE_FAILED {
            destroy();
        };
        if (first != last) {
            uninitialized_append(first, last);
        }
    }

    constexpr bidirectional_vector(std::initializer_list<T> ilist,
        allocator_type const& alloc = allocator_type())
        : bidirectional_vector(construct_allocated,
              static_cast<size_type>(ilist.size()) + 1, alloc) {
        BV_ON_SCOPE_FAILED {
            destroy();
        };
        if (ilist.size() != 0) {
            uninitialized_append(ilist.begin(), ilist.end());
        }
    }

    constexpr bidirectional_vector(bidirectional_vector const& other)
        : bidirectional_vector(other,
              alloc_traits::select_on_container_copy_construction(
                  other.tail_.allocator)) {}

    constexpr bidirectional_vector(bidirectional_vector const& other,
        std::type_identity_t<allocator_type> const& alloc)
        : bidirectional_vector(construct_allocated,
              other.empty() ? 0 : other.allocation_size(), alloc) {
        BV_ON_SCOPE_FAILED {
            destroy();
        };
        if (!other.empty()) {
            auto const [first, second] = other.segments();
            uninitialized_append(first.begin(), first.end());
            uninitialized_append(second.begin(), second.end());
        }
    }

    constexpr bidirectional_vector(bidirectional_vector&& other) noexcept
        : data_(std::exchange(other.data_, nullptr))
        , data_end_(std::exchange(other.data_end_, nullptr))
        , front_(std::exchange(other.front_, nullptr))
        , tail_{
              .back = std::exchange(other.tail_.back, nullptr),
              .allocator = std::move(other.tail_.allocator),
          } {}

    constexpr bidirectional_vector(bidirectional_vector&& other,
        std::type_identity_t<allocator_type> const& alloc) noexcept
    requires alloc_traits::is_always_equal::value
        : data_(std::exchange(other.data_, nullptr))
        , data_end_(std::exchange(other.data_end_, nullptr))
        , front_(std::exchange(other.front_, nullptr))
        , tail_{
              .back = std::exchange(other.tail_.back, nullptr),
              .allocator = alloc,
          } {}

    constexpr bidirectional_vector(bidirectional_vector&& other,
        std::type_identity_t<allocator_type> const& alloc)
        : bidirectional_vector(construct_allocated,
              alloc == other.tail_.allocator || other.empty()
                  ? 0
                  : other.allocation_size(),
              alloc) {
        if (alloc == other.tail_.allocator) {
            data_ = std::exchange(other.data_, nullptr);
            data_end_ = std::exchange(other.data_end_, nullptr);
            front_ = std::exchange(other.front_, nullptr);
            tail_.back = std::exchange(other.tail_.back, nullptr);
        } else if (!other.empty()) {
            BV_ON_SCOPE_FAILED {
                destroy();
            };
            auto const [first, second] = other.segments();
            uninitialized_append(std::make_move_iterator(first.begin()),
                std::make_move_iterator(first.end()));
            uninitialized_append(std::make_move_iterator(second.begin()),
                std::make_move_iterator(second.end()));
        }
    }

    constexpr bidirectional_vector& operator=(
        bidirectional_vector const& other) {
        if (std::addressof(other) != this) {
            destroy();
            if constexpr (alloc_traits::propagate_on_container_copy_assignment::
                              value) {
                tail_.allocator = other.tail_.allocator;
            }
            if (!other.empty()) {
                grow_to(other.allocation_size());
                auto const [first, second] = other.segments();
                append_range(first);
                append_range(second);
            }
        }

        return *this;
    }

    constexpr bidirectional_vector&
    operator=(bidirectional_vector&& other) noexcept(
        alloc_traits::propagate_on_container_move_assignment::value ||
        alloc_traits::is_always_equal::value) {
        destroy();

        if constexpr (alloc_traits::propagate_on_container_move_assignment::
                          value) {
            data_ = std::exchange(other.data_, nullptr);
            data_end_ = std::exchange(other.data_end_, nullptr);
            front_ = std::exchange(other.front_, nullptr);
            tail_.back = std::exchange(other.tail_.back, nullptr);
            tail_.allocator = std::move(other.tail_.allocator);
        } else if constexpr (alloc_traits::is_always_equal::value) {
            data_ = std::exchange(other.data_, nullptr);
            data_end_ = std::exchange(other.data_end_, nullptr);
            front_ = std::exchange(other.front_, nullptr);
            tail_.back = std::exchange(other.tail_.back, nullptr);
        } else if (tail_.allocator == other.tail_.allocator) {
            data_ = std::exchange(other.data_, nullptr);
            data_end_ = std::exchange(other.data_end_, nullptr);
            front_ = std::exchange(other.front_, nullptr);
            tail_.back = std::exchange(other.tail_.back, nullptr);
        } else if (!other.empty()) {
            BV_ON_SCOPE_FAILED {
                destroy();
            };
            grow_to(other.allocation_size());
            auto const [first, second] = other.segments();
            if constexpr (std::is_trivially_copyable_v<value_type>) {
                append(first.begin(), first.end());
                append(second.begin(), second.end());
            } else {
                append(std::make_move_iterator(first.begin()),
                    std::make_move_iterator(first.end()));
                append(std::make_move_iterator(second.begin()),
                    std::make_move_iterator(second.end()));
            }
        }

        return *this;
    }

    constexpr void swap(bidirectional_vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(front_, other.front_);
        std::swap(tail_.back, other.tail_.back);
        std::swap(data_end_, other.data_end_);
        if constexpr (alloc_traits::propagate_on_container_swap::value) {
            std::swap(tail_.allocator, other.tail_.allocator);
        }
    }

    friend constexpr void swap(
        bidirectional_vector& left, bidirectional_vector& right) noexcept {
        left.swap(right);
    }

    [[nodiscard]] constexpr reference front() noexcept {
        assert(!empty());
        return *front_;
    }

    [[nodiscard]] constexpr const_reference front() const noexcept {
        assert(!empty());
        return *front_;
    }

    [[nodiscard]] constexpr reference back() noexcept {
        assert(!empty());
        auto src = tail_.back - 1;
        if (src < buffer_begin()) {
            src = buffer_end() - 1;
        }

        return *src;
    }

    [[nodiscard]] constexpr const_reference back() const noexcept {
        assert(!empty());
        auto src = tail_.back - 1;
        if (src < buffer_begin()) {
            src = buffer_end() - 1;
        }

        return *src;
    }

    BV_REINITIALIZES constexpr void clear() noexcept {
        auto const [first, second] = segments();
        destroy(second.rbegin(), second.rend());
        destroy(first.rbegin(), first.rend());
        tail_.back = front_;
    }

    BV_REINITIALIZES constexpr void rclear() noexcept {
        auto const [first, second] = segments();
        destroy(first.begin(), first.end());
        destroy(second.begin(), second.end());
        front_ = tail_.back;
    }

    [[nodiscard]] constexpr bool empty() const noexcept {
        return front_ == tail_.back;
    }

    [[nodiscard]] constexpr size_type size() const noexcept {
        if (std::is_constant_evaluated()) {
            if (empty()) {
                return 0u;
            }
        }

        auto const shift = is_segmented()
            ? static_cast<difference_type>(allocation_size())
            : 0;
        return static_cast<size_type>(tail_.back - front_ + shift);
    }

    [[nodiscard]] constexpr allocator_type get_allocator() const noexcept {
        return tail_.allocator;
    }

    [[nodiscard]] constexpr size_type capacity() const noexcept {
        auto const result = allocation_size(); // sentinel position required
        return result - (result > 0);
    }

    constexpr void reserve(size_type new_cap) {
        if (new_cap > capacity()) {
            grow_to(new_cap + 1);
        }
    }

    [[nodiscard]] constexpr size_type max_size() const noexcept {
        auto const max_allocatable = alloc_traits::max_size(tail_.allocator);
        auto const max_capacity = max_allocatable - 1;
        constexpr auto difference_max =
            static_cast<size_type>(std::numeric_limits<difference_type>::max());
        return std::min<size_type>(difference_max, max_capacity);
    }

    [[nodiscard]] constexpr reference operator[](difference_type idx) noexcept {
        idx = idx < 0 ? static_cast<difference_type>(size()) + idx : idx;
        auto const [frontend, backend] = segments();
        assert(static_cast<size_type>(idx) < frontend.size() + backend.size());
        auto const condition = static_cast<size_type>(idx) < frontend.size();
        auto* const ptr = condition ? frontend.data() : backend.data();
        auto const shift =
            condition ? 0 : static_cast<difference_type>(frontend.size());
        return ptr[idx - shift];
    }

    [[nodiscard]] constexpr const_reference operator[](
        difference_type idx) const noexcept {
        idx = idx < 0 ? static_cast<difference_type>(size()) + idx : idx;
        auto const [frontend, backend] = segments();
        assert(static_cast<size_type>(idx) < frontend.size() + backend.size());
        auto const condition = static_cast<size_type>(idx) < frontend.size();
        auto* const ptr = condition ? frontend.data() : backend.data();
        auto const shift =
            condition ? 0 : static_cast<difference_type>(frontend.size());
        return ptr[idx - shift];
    }

    [[nodiscard]] constexpr reference at(difference_type idx) {
        idx = idx < 0 ? static_cast<size_type>(size()) + idx : idx;
        auto const [frontend, backend] = segments();
        if (static_cast<size_type>(idx) >= frontend.size() + backend.size()) {
            throw std::out_of_range(
                "Access failed at biderectional_vector::at");
        }

        auto const condition = static_cast<size_type>(idx) < frontend.size();
        auto* const ptr = condition ? frontend.data() : backend.data();
        auto const shift =
            condition ? 0 : static_cast<difference_type>(frontend.size());
        return ptr[idx - shift];
    }

    [[nodiscard]] constexpr const_reference at(difference_type idx) const {
        idx = idx < 0 ? static_cast<size_type>(size()) + idx : idx;
        auto const [frontend, backend] = segments();
        if (static_cast<size_type>(idx) >= frontend.size() + backend.size()) {
            throw std::out_of_range(
                "Access failed at biderectional_vector::at");
        }

        auto const condition = static_cast<size_type>(idx) < frontend.size();
        auto* const ptr = condition ? frontend.data() : backend.data();
        auto const shift =
            condition ? 0 : static_cast<difference_type>(frontend.size());
        return ptr[idx - shift];
    }

    [[nodiscard]] constexpr auto begin() noexcept BV_LIFETIMEBOUND {
        return iterator(*this, front_);
    }
    [[nodiscard]] constexpr auto begin() const noexcept BV_LIFETIMEBOUND {
        return const_iterator(*this, front_);
    }
    [[nodiscard]] constexpr auto cbegin() const noexcept BV_LIFETIMEBOUND {
        return const_iterator(*this, front_);
    }
    [[nodiscard]] constexpr auto end() noexcept BV_LIFETIMEBOUND {
        return iterator(*this, tail_.back);
    }
    [[nodiscard]] constexpr auto end() const noexcept BV_LIFETIMEBOUND {
        return const_iterator(*this, tail_.back);
    }
    [[nodiscard]] constexpr auto cend() const noexcept BV_LIFETIMEBOUND {
        return const_iterator(*this, tail_.back);
    }
    [[nodiscard]] constexpr auto rbegin() noexcept BV_LIFETIMEBOUND {
        return reverse_iterator(*this, tail_.back);
    }
    [[nodiscard]] constexpr auto rbegin() const noexcept BV_LIFETIMEBOUND {
        return const_reverse_iterator(*this, tail_.back);
    }
    [[nodiscard]] constexpr auto crbegin() const noexcept BV_LIFETIMEBOUND {
        return const_reverse_iterator(*this, tail_.back);
    }
    [[nodiscard]] constexpr auto rend() noexcept BV_LIFETIMEBOUND {
        return reverse_iterator(*this, front_);
    }
    [[nodiscard]] constexpr auto rend() const noexcept BV_LIFETIMEBOUND {
        return const_reverse_iterator(*this, front_);
    }
    [[nodiscard]] constexpr auto crend() const noexcept BV_LIFETIMEBOUND {
        return const_reverse_iterator(*this, front_);
    }
    [[nodiscard]] constexpr auto contiguous_split() noexcept BV_LIFETIMEBOUND {
        if (std::is_constant_evaluated()) {
            if (tail_.back == nullptr) {
                return iterator(*this, tail_.back);
            }
        }

        return iterator(*this, is_segmented() ? data_ : tail_.back);
    }

    [[nodiscard]] constexpr auto
    contiguous_split() const noexcept BV_LIFETIMEBOUND {
        if (std::is_constant_evaluated()) {
            if (tail_.back == nullptr) {
                return const_iterator(*this, tail_.back);
            }
        }

        return const_iterator(*this, is_segmented() ? data_ : tail_.back);
    }

    [[nodiscard]] constexpr auto
    ccontiguous_split() const noexcept BV_LIFETIMEBOUND {
        return contiguous_split();
    }

    [[nodiscard]] constexpr auto rcontiguous_split() noexcept BV_LIFETIMEBOUND {
        if (std::is_constant_evaluated()) {
            if (front_ == nullptr) {
                return reverse_iterator(*this, front_);
            }
        }

        return reverse_iterator(*this, is_segmented() ? data_end_ : front_);
    }

    [[nodiscard]] constexpr auto
    rcontiguous_split() const noexcept BV_LIFETIMEBOUND {
        if (std::is_constant_evaluated()) {
            if (front_ == nullptr) {
                return const_reverse_iterator(*this, front_);
            }
        }

        return const_reverse_iterator(
            *this, is_segmented() ? data_end_ : front_);
    }

    [[nodiscard]] constexpr auto
    crcontiguous_split() const noexcept BV_LIFETIMEBOUND {
        return rcontiguous_split();
    }

    [[nodiscard]] constexpr auto contiguous_partition() const noexcept {
        auto const [frontend, backend] = segments();
        return std::pair(std::span<value_type const>(frontend),
            std::span<value_type const>(backend));
    }

    [[nodiscard]] constexpr auto ccontiguous_partition() const noexcept {
        return contiguous_partition();
    }

    [[nodiscard]] constexpr auto contiguous_partition() noexcept {
        return segments();
    }

    constexpr void normalize() noexcept(
        std::is_nothrow_move_assignable_v<value_type> &&
        std::is_nothrow_move_constructible_v<value_type> &&
        std::is_nothrow_swappable_v<value_type>)
    requires details::move_insertable_with<value_type, allocator_type>
    {
        if (!is_segmented()) {
            return;
        }

        if constexpr (!std::is_nothrow_move_assignable_v<value_type> ||
            !std::is_nothrow_move_constructible_v<value_type>) {
            auto const new_cap = calculate_allocation(1, allocation_size());
            bidirectional_vector copy(
                construct_allocated, new_cap, tail_.allocator);
            // ensure it won't wrap around
            copy.front_ = copy.data_;
            copy.tail_.back = copy.data_;
            auto const [frontend, backend] = segments();
            copy.uninitialized_append(std::make_move_iterator(frontend.begin()),
                std::make_move_iterator(frontend.end()));
            copy.uninitialized_append(std::make_move_iterator(backend.begin()),
                std::make_move_iterator(backend.end()));
            this->swap(copy);
        } else {
            auto const [frontend, backend] = segments();
            if (frontend.size() < backend.size()) {
                auto const uninit = std::span(
                    std::to_address(tail_.back), std::to_address(front_));
                auto const to_move_init =
                    frontend.first(std::min(uninit.size(), frontend.size()));
                auto const typical = [&]() {
                    auto* const src_end =
                        to_move_init.data() + to_move_init.size();
                    for (auto *dst = uninit.data(), *src = to_move_init.data();
                        src != src_end; ++dst, ++src) {
                        alloc_traits::construct(
                            tail_.allocator, dst, std::move(*src));
                    }
                };
                if (std::is_constant_evaluated()) {
                    typical();
                } else if constexpr (std::is_trivially_copyable_v<value_type> &&
                    std::is_trivially_move_constructible_v<value_type> &&
                    std::is_trivially_move_assignable_v<value_type>) {
                    memcpy(uninit.data(), to_move_init.data(),
                        to_move_init.size_bytes());
                } else {
                    typical();
                }
                details::shift_left(frontend, to_move_init.size());
                destroy(frontend.last(to_move_init.size()));

                auto const elements = std::span(data_, data_ + size());
                details::rotate(elements.begin(),
                    elements.begin() + backend.size(), elements.end());
                front_ = data_;
                tail_.back = data_ + elements.size();
            } else {
                auto uninit = std::span(
                    std::to_address(tail_.back), std::to_address(front_));
                auto const to_move_init =
                    backend.last(std::min(uninit.size(), backend.size()));
                uninit = uninit.last(to_move_init.size());

                auto const typical = [&]() {
                    auto* const src_end =
                        to_move_init.data() + to_move_init.size();

                    for (auto *dst = uninit.data(), *src = to_move_init.data();
                        src != src_end; ++dst, ++src) {
                        alloc_traits::construct(
                            tail_.allocator, dst, std::move(*src));
                    }
                };

                if (std::is_constant_evaluated()) {
                    typical();
                } else if constexpr (std::is_trivially_copyable_v<value_type> &&
                    std::is_trivially_move_constructible_v<value_type> &&
                    std::is_trivially_move_assignable_v<value_type>) {
                    memcpy(uninit.data(), to_move_init.data(),
                        to_move_init.size_bytes());
                } else {
                    typical();
                }
                details::shift_right(backend, to_move_init.size());
                destroy(backend.first(to_move_init.size()));

                auto const elements = std::span(data_end_ - size(), data_end_);
                details::rotate(elements.begin(),
                    elements.begin() + backend.size(), elements.end());
                front_ = data_end_ - elements.size();
                tail_.back = data_end_;
            }
        }
    }

    constexpr void shrink_to_fit() {
        if (size() == capacity()) {
            return;
        }

        bidirectional_vector copy(tail_.allocator);
        copy.grow_to(size() + 1);
        copy.assign(
            std::make_move_iterator(begin()), std::make_move_iterator(end()));
        this->swap(copy);
    }

    constexpr void resize(size_type new_size) {
        auto const cmp = new_size <=> size();
        if (cmp < 0) {
            auto const destroy_count = size() - new_size;
            destroy(rbegin(), rbegin() + destroy_count);
            tail_.back = (end() - destroy_count).ptr();
            return;
        }

        if (cmp == 0) {
            return;
        }

        if (capacity() < new_size) {
            auto const new_cap =
                calculate_allocation(new_size - capacity(), allocation_size());
            bidirectional_vector copy(
                construct_allocated, new_cap, tail_.allocator);
            copy.uninitialized_append(std::make_move_iterator(begin()),
                std::make_move_iterator(end()));
            copy.uninitialized_append(new_size - size());
            this->swap(copy);
        } else {
            uninitialized_append(new_size - size());
        }
    }

    constexpr void rresize(size_type new_size) {
        auto const cmp = new_size <=> size();
        if (cmp < 0) {
            auto const destroy_count = size() - new_size;
            destroy(begin(), begin() + destroy_count);
            front_ = (begin() + destroy_count).ptr();
            return;
        }

        if (cmp == 0) {
            return;
        }

        if (capacity() < new_size) {
            auto const new_cap =
                calculate_allocation(new_size - capacity(), allocation_size());
            bidirectional_vector copy(
                construct_allocated, new_cap, tail_.allocator);
            copy.uninitialized_prepend(std::make_move_iterator(begin()),
                std::make_move_iterator(end()));
            copy.uninitialized_prepend(new_size - copy.size());
            this->swap(copy);
        } else {
            uninitialized_prepend(new_size - size());
        }
    }

    constexpr void resize(size_type new_size, const_reference value) {
        auto const cmp = new_size <=> size();
        if (cmp < 0) {
            auto const destroy_count = size() - new_size;
            destroy(rbegin(), rbegin() + destroy_count);
            tail_.back = (end() - destroy_count).ptr();
            return;
        }

        if (cmp == 0) {
            return;
        }

        append(new_size - size(), value);
    }

    constexpr void rresize(size_type new_size, const_reference value) {
        auto const cmp = new_size <=> size();
        if (cmp < 0) {
            auto const destroy_count = size() - new_size;
            destroy(begin(), begin() + destroy_count);
            front_ = (begin() + destroy_count).ptr();
            return;
        }

        if (cmp == 0) {
            return;
        }

        prepend(new_size - size(), value);
    }

    constexpr void pop_back() noexcept {
        assert(size() > 0);
        auto const back =
            tail_.back == buffer_begin() ? buffer_end() : tail_.back;
        tail_.back = back - 1;
        alloc_traits::destroy(tail_.allocator, back_address());
    }

    constexpr void pop_front() noexcept {
        assert(size() > 0);
        auto const src = front_++;
        if (front_ == buffer_end()) {
            front_ = buffer_begin();
        }

        alloc_traits::destroy(tail_.allocator, std::to_address(src));
    }

    constexpr void assign(size_type count, const_reference value) {
        auto const to_assign = std::min(count, size());
        resize(count, value);
        std::ranges::fill_n(begin(), to_assign, value);
    }

    constexpr void assign(std::initializer_list<value_type> ilist) {
        assign(ilist.begin(), ilist.end());
    }

    template <std::input_iterator It>
    requires std::constructible_from<T, std::iter_reference_t<It>> &&
        (!std::forward_iterator<It> ||
            std::is_assignable_v<T&, std::iter_reference_t<It>>)
    constexpr void assign(It first, It last) {
        assign_impl(std::move(first), std::move(last));
    }

    constexpr reverse_iterator erase(const_reverse_iterator pos) noexcept(
        std::is_nothrow_move_assignable_v<value_type>) {
        auto const [frontend, backend] = segments();
        auto* const ptr = const_cast<T*>(to_address(pos));
        assert(in_range(frontend, ptr) || in_range(backend, ptr));
        if (in_range(frontend, ptr)) {
            details::shift_right(frontend.data(), ptr + 1, 1);
        } else {
            details::shift_right(backend.data(), ptr + 1, 1);
            if (!frontend.empty()) {
                backend.front() = std::move(frontend.back());
                details::shift_right(frontend, 1);
            }
        }

        pop_front();
        return reverse_iterator(pos);
    }

    constexpr iterator erase(const_iterator pos) noexcept(
        std::is_nothrow_move_assignable_v<value_type>) {
        auto const [frontend, backend] = segments();
        auto* const ptr = const_cast<value_type*>(to_address(pos));
        assert(in_range(frontend, ptr) || in_range(backend, ptr));
        if (in_range(backend, ptr)) {
            details::shift_left(ptr, std::to_address(backend.end()), 1);
        } else {
            details::shift_left(ptr, std::to_address(frontend.end()), 1);
            if (!backend.empty()) {
                frontend.back() = std::move(backend.front());
                details::shift_left(backend, 1);
            }
        }

        pop_back();
        return iterator(pos);
    }

    constexpr iterator
    erase(const_iterator first, const_iterator last) noexcept(
        std::is_nothrow_move_assignable_v<value_type>) {
        assert(first.buffer_ == last.buffer_ && first.buffer_ == this);
        assert(first <= last);
        auto const erased_distance = std::ranges::distance(first, last);
        if (erased_distance == 0) {
            return last;
        }

        if (std::cmp_equal(erased_distance, size())) {
            clear();
            return end();
        }

        assert(std::cmp_less(erased_distance, size()));
        auto const [frontend, backend] = segments();
        auto const [erased_frontend, erased_backend] = split_range(first, last);
        if (erased_backend.empty()) {
            assert(erased_distance == std::ranges::distance(erased_frontend));
            details::shift_left(std::to_address(erased_frontend.begin()),
                std::to_address(frontend.end()), erased_distance);
            auto const frontend_remaining =
                frontend.size() - static_cast<size_t>(erased_distance);
            auto const move_from_back =
                std::min(static_cast<size_t>(erased_distance), backend.size());

            std::ranges::move(backend.first(move_from_back),
                frontend.data() + frontend_remaining);
            details::shift_left(backend, move_from_back);
            destroy(backend.last(move_from_back));
            auto const fdelta = size() - erased_distance;
            auto const bdelta = erased_distance;
            auto const dewrapped = move_from_back > 0 &&
                erased_distance >= std::ranges::distance(backend);
            tail_.back = dewrapped ? front_ + fdelta : tail_.back - bdelta;
            destroy(dewrapped ? tail_.back : data_end_, data_end_);
        } else if (auto const relocation =
                       std::span(std::to_address(erased_backend.end()),
                           std::to_address(backend.end()));
            erased_frontend.empty()) {
            auto* const back_address =
                std::to_address(details::shift_left(erased_backend.data(),
                    std::to_address(backend.end()), erased_backend.size())
                        .end());
            destroy(back_address, std::to_address(backend.end()));
            if constexpr (std::same_as<decltype(buffer_begin()),
                              decltype(buffer_begin_address())>) {
                tail_.back = back_address;
            } else {
                tail_.back =
                    buffer_begin() + (back_address - buffer_begin_address());
            }
        } else if (relocation.size() <= erased_frontend.size()) {
            // Relocation elements can fit entierly in frontend
            std::ranges::move(relocation, erased_frontend.data());
            destroy(erased_frontend.subspan(relocation.size()));
            destroy(backend);
            auto* const back_address =
                erased_frontend.data() + relocation.size();
            if constexpr (std::same_as<decltype(buffer_begin()),
                              decltype(buffer_begin_address())>) {
                tail_.back = back_address;
            } else {
                tail_.back =
                    buffer_begin() + (back_address - buffer_begin_address());
            }
        } else {
            // Suffix of the relocation is leftover in the backend
            std::ranges::move(relocation.first(erased_frontend.size()),
                erased_frontend.data());
            details::shift_left(erased_backend.data(),
                std::to_address(backend.end()), erased_distance);
            destroy(tail_.back - erased_distance, tail_.back);
            tail_.back -= erased_distance;
        }

        return iterator(first);
    }

    constexpr reverse_iterator
    erase(const_reverse_iterator first, const_reverse_iterator last) noexcept(
        std::is_nothrow_move_assignable_v<value_type>) {
        assert(first.buffer_ == last.buffer_ && first.buffer_ == this);
        assert(first <= last);
        auto const erased_distance = std::ranges::distance(first, last);
        if (erased_distance == 0) {
            return last;
        }

        if (std::cmp_equal(erased_distance, size())) {
            rclear();
            return rend();
        }

        assert(std::cmp_less(erased_distance, size()));
        auto const [frontend, backend] = segments();
        auto const [erased_frontend, erased_backend] = split_range(first, last);
        if (erased_frontend.empty()) {
            assert(erased_distance == std::ranges::distance(erased_backend));
            details::shift_right(backend.data(),
                std::to_address(erased_backend.end()), erased_distance);
            auto const move_from_front =
                std::min(static_cast<size_t>(erased_distance), frontend.size());
            std::ranges::move(frontend.last(move_from_front), backend.begin());
            details::shift_right(frontend, move_from_front);
            destroy(frontend.first(move_from_front));
            auto const fdelta = erased_distance - frontend.size();
            auto const bdelta = erased_distance;
            auto const dewrapped = move_from_front > 0 &&
                erased_distance >= std::ranges::distance(frontend);
            front_ = dewrapped ? data_ + fdelta : front_ + bdelta;
            destroy(dewrapped ? data_ : front_, front_);

        } else if (erased_backend.empty()) {
            details::shift_right(frontend.data(),
                std::to_address(erased_frontend.end()), erased_frontend.size());
            destroy(frontend.first(erased_frontend.size()));
            front_ += erased_frontend.size();
            front_ = front_ == data_end_ ? data_ : front_;
        } else if (auto const relocation =
                       std::span(frontend.data(), erased_frontend.data());
            relocation.size() <= erased_backend.size()) {
            // Relocation elements can fit entirely in backend segment
            auto const dst = tail_.back - std::ranges::distance(backend) +
                (std::ranges::distance(erased_backend) -
                    std::ranges::distance(relocation));
            std::ranges::move(relocation, std::to_address(dst));
            destroy(erased_backend.data(), std::to_address(dst));
            destroy(frontend);
            front_ = dst;
        } else {
            // Prefix of the relocation is leftover in the frontend
            std::ranges::move(
                relocation.last(erased_backend.size()), erased_backend.data());
            details::shift_right(frontend.data(),
                std::to_address(erased_frontend.end()), erased_distance);
            destroy(frontend.first(erased_distance));
            front_ += erased_distance;
        }

        return reverse_iterator(first);
    }

    template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    constexpr void assign_range(R&& src) {
        assign_impl(std::ranges::begin(src), std::ranges::end(src));
    }

    template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    constexpr void append_range(R&& src) {
        append(std::ranges::begin(src), std::ranges::end(src));
    }

    template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    constexpr iterator insert_range(const_iterator pos, R&& src) {
        return insert_impl(pos, std::ranges::begin(src), std::ranges::end(src));
    }

    template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    constexpr reverse_iterator insert_range(
        const_reverse_iterator pos, R&& src) {
        return insert_impl(pos, std::ranges::begin(src), std::ranges::end(src));
    }

    template <std::ranges::input_range R>
    requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    constexpr void prepend_range(R&& src) {
        prepend(std::ranges::begin(src), std::ranges::end(src));
    }

    constexpr void push_back(value_type const& data)
    requires details::copy_insertable_with<value_type, allocator_type>
    {
        emplace_back(data);
    }

    constexpr void push_back(value_type&& data)
    requires details::move_insertable_with<value_type, allocator_type>
    {
        emplace_back(std::move(data));
    }

    constexpr void push_front(value_type const& data)
    requires details::copy_insertable_with<value_type, allocator_type>
    {
        emplace_front(data);
    }

    constexpr void push_front(value_type&& data)
    requires details::move_insertable_with<value_type, allocator_type>
    {
        emplace_front(std::move(data));
    }

    template <typename... Args>
    requires details::emplace_constructible_with<allocator_type, value_type,
                 Args...> &&
        details::move_insertable_with<value_type, allocator_type>
    constexpr reference emplace_back(Args&&... args) {
        if (size() == capacity()) {
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(1, allocation_size()), tail_.allocator);
            assert(copy.capacity() > capacity());
            copy.emplace_back(std::forward<Args>(args)...);
            copy.uninitialized_prepend(std::make_move_iterator(begin()),
                std::make_move_iterator(end()));
            this->swap(copy);
            return back();
        }

        auto const dst =
            tail_.back == buffer_end() ? buffer_begin() : tail_.back;
        alloc_traits::construct(
            tail_.allocator, std::to_address(dst), std::forward<Args>(args)...);
        tail_.back = dst + 1;
        return *dst;
    }

    template <typename... Args>
    requires details::emplace_constructible_with<allocator_type, value_type,
                 Args...> &&
        details::move_insertable_with<value_type, allocator_type>
    constexpr reference emplace_front(Args&&... args) {
        if (size() == capacity()) {
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(1, allocation_size()), tail_.allocator);
            assert(copy.capacity() > capacity());
            copy.emplace_back(std::forward<Args>(args)...);
            copy.uninitialized_append(std::make_move_iterator(begin()),
                std::make_move_iterator(end()));
            this->swap(copy);
            return back();
        }

        auto const dst = (front_ == buffer_begin() ? buffer_end() : front_) - 1;
        alloc_traits::construct(
            tail_.allocator, std::to_address(dst), std::forward<Args>(args)...);
        front_ = dst;
        return front();
    }

    template <typename F, typename... Args>
    requires details::generatable_with<value_type, allocator_type, F,
                 Args...> &&
        details::move_insertable_with<value_type, allocator_type>
    reference generate_back(F&& func, Args&&... args) {
        if (size() == capacity()) {
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(1, allocation_size()), tail_.allocator);
            assert(copy.capacity() > capacity());
            copy.generate_back(std::forward<Args>(args)...);
            copy.uninitialized_prepend(std::make_move_iterator(begin()),
                std::make_move_iterator(end()));
            this->swap(copy);
            return back();
        }

        auto const dst =
            tail_.back == buffer_end() ? buffer_begin() : tail_.back;
        // Not constexpr pre-c++26 :(
        auto* ptr = ::new (std::to_address(dst))
            T(std::invoke(std::forward<F>(func), std::forward<Args>(args)...));
        tail_.back = dst + 1;
        return *ptr;
    }

    template <typename F, typename... Args>
    requires details::generatable_with<value_type, allocator_type, F,
                 Args...> &&
        details::move_insertable_with<value_type, allocator_type>
    reference generate_front(F&& func, Args&&... args) {
        if (size() == capacity()) {
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(1, allocation_size()), tail_.allocator);
            assert(copy.capacity() > capacity());
            copy.generate_back(std::forward<Args>(args)...);
            copy.uninitialized_append(std::make_move_iterator(begin()),
                std::make_move_iterator(end()));
            this->swap(copy);
            return back();
        }

        auto const dst = (front_ == buffer_begin() ? buffer_end() : front_) - 1;
        // Not constexpr pre-c++26 :(
        auto* ptr = ::new (std::to_address(dst))
            T(std::invoke(std::forward<F>(func), std::forward<Args>(args)...));
        front_ = dst;
        return *ptr;
    }

    template <typename... Args>
    requires details::emplace_constructible_with<allocator_type, value_type,
                 Args...> &&
        details::move_insertable_with<value_type, allocator_type> &&
        std::is_move_assignable_v<value_type>
    constexpr iterator emplace(const_iterator pos, Args&&... args) {
        if (pos == end()) {
            emplace_back(std::forward<Args>(args)...);
            return end() - 1;
        }

        if (capacity() == size()) {
            auto const idx = pos - cbegin();
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(1, allocation_size()), tail_.allocator);
            assert(copy.capacity() > capacity());
            copy.emplace_back(std::forward<Args>(args)...);
            copy.uninitialized_prepend(std::make_move_iterator(begin()),
                std::make_move_iterator(iterator(pos)));
            copy.uninitialized_append(std::make_move_iterator(iterator(pos)),
                std::make_move_iterator(end()));
            this->swap(copy);
            return begin() + idx;
        } else {
            auto const idx = pos - cbegin();
            emplace_back(std::forward<Args>(args)...);
            std::ranges::rotate(begin() + idx, end() - 1, end());
            return begin() + idx;
        }
    }

    template <typename... Args>
    requires details::emplace_constructible_with<allocator_type, value_type,
                 Args...> &&
        details::move_insertable_with<value_type, allocator_type> &&
        std::is_move_assignable_v<value_type>
    constexpr reverse_iterator emplace(
        const_reverse_iterator pos, Args&&... args) {
        if (pos == crend()) {
            emplace_front(std::forward<Args>(args)...);
            return rend() - 1;
        }

        if (capacity() == size()) {
            auto const ridx = pos - crbegin();
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(1, allocation_size()), tail_.allocator);
            assert(copy.capacity() > capacity());
            copy.emplace_back(std::forward<Args>(args)...);
            copy.uninitialized_append(
                std::make_move_iterator(iterator(*this, pos.ptr())),
                std::make_move_iterator(end()));
            copy.uninitialized_prepend(std::make_move_iterator(begin()),
                std::make_move_iterator(iterator(*this, pos.ptr())));
            this->swap(copy);
            return rbegin() + ridx;
        } else {
            auto const ridx = pos - crbegin();
            emplace_front(std::forward<Args>(args)...);
            std::ranges::rotate(rbegin() + ridx, rend() - 1, rend());
            return rbegin() + ridx;
        }
    }

    constexpr iterator insert(const_iterator pos, const_reference value)
    requires details::copy_insertable_with<value_type, allocator_type> &&
        std::is_copy_assignable_v<value_type> &&
        std::is_move_assignable_v<value_type>
    {
        return emplace(pos, value);
    }

    constexpr reverse_iterator insert(
        const_reverse_iterator pos, const_reference value)
    requires details::copy_insertable_with<value_type, allocator_type> &&
        std::is_copy_assignable_v<value_type> &&
        std::is_move_assignable_v<value_type>
    {
        return emplace(pos, value);
    }

    constexpr iterator insert(const_iterator pos, value_type&& value)
    requires details::move_insertable_with<value_type, allocator_type> &&
        std::is_move_assignable_v<value_type>
    {
        return emplace(pos, std::move(value));
    }

    constexpr reverse_iterator insert(
        const_reverse_iterator pos, value_type&& value)
    requires details::move_insertable_with<value_type, allocator_type> &&
        std::is_move_assignable_v<value_type>
    {
        return emplace(pos, std::move(value));
    }

    constexpr iterator insert(
        const_iterator pos, size_type count, const_reference value)
    requires details::copy_insertable_with<value_type, allocator_type> &&
        std::is_copy_assignable_v<value_type> &&
        std::is_move_assignable_v<value_type>
    {
        if (!count) {
            return iterator(pos);
        }

        if (pos == end()) {
            append(count, value);
            return end() - count;
        }

        if (capacity() - size() < count) {
            auto const idx = pos - cbegin();
            auto [frontend, backend] = segments();
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(count, allocation_size()),
                tail_.allocator);
            assert(copy.capacity() >= capacity() + count);
            copy.uninitialized_append(std::make_move_iterator(begin()),
                std::make_move_iterator(iterator(pos)));
            copy.uninitialized_append(count, value);
            copy.uninitialized_append(std::make_move_iterator(iterator(pos)),
                std::make_move_iterator(end()));
            this->swap(copy);
            return begin() + idx;
        } else {
            auto const idx = pos - cbegin();
            uninitialized_append(count, value);
            std::ranges::rotate(begin() + idx, end() - count, end());
            return begin() + idx;
        }
    }

    constexpr reverse_iterator insert(
        const_reverse_iterator pos, size_type count, const_reference value)
    requires details::copy_insertable_with<value_type, allocator_type> &&
        std::is_copy_assignable_v<value_type> &&
        std::is_move_assignable_v<value_type>
    {
        if (!count) {
            return reverse_iterator(pos);
        }

        if (pos == rend()) {
            prepend(count, value);
            return rend() - count;
        }

        if (capacity() - size() < count) {
            auto const ridx = pos - crbegin();
            auto [frontend, backend] = segments();
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(count, allocation_size()),
                tail_.allocator);
            copy.uninitialized_append(std::make_move_iterator(begin()),
                std::make_move_iterator(iterator(pos.base())));
            copy.uninitialized_append(count, value);
            copy.uninitialized_append(
                std::make_move_iterator(iterator(pos.base())),
                std::make_move_iterator(end()));
            this->swap(copy);
            return rbegin() + ridx;
        } else {
            auto const ridx = pos - crbegin();
            uninitialized_prepend(count, value);
            std::ranges::rotate(rbegin() + ridx, rend() - count, rend());
            return rbegin() + ridx;
        }
    }

    template <std::input_iterator It>
    requires std::constructible_from<value_type, std::iter_reference_t<It>>
    constexpr iterator insert(const_iterator pos, It first, It last)
    requires details::move_insertable_with<value_type, allocator_type> &&
        std::is_move_assignable_v<value_type>
    {
        return insert_impl(pos, std::move(first), std::move(last));
    }

    template <std::input_iterator It>
    requires std::constructible_from<value_type, std::iter_reference_t<It>>
    constexpr reverse_iterator insert(
        const_reverse_iterator pos, It first, It last)
    requires details::move_insertable_with<value_type, allocator_type> &&
        std::is_move_assignable_v<value_type>
    {
        return insert_impl(pos, std::move(first), std::move(last));
    }

    constexpr iterator insert(
        const_iterator pos, std::initializer_list<value_type> ilist)
    requires details::copy_insertable_with<value_type, allocator_type> &&
        std::is_move_assignable_v<value_type>
    {
        return insert(pos, ilist.begin(), ilist.end());
    }

    constexpr reverse_iterator insert(
        const_reverse_iterator pos, std::initializer_list<value_type> ilist)
    requires details::copy_insertable_with<value_type, allocator_type> &&
        std::is_move_assignable_v<value_type>
    {
        return insert(pos, ilist.begin(), ilist.end());
    }

private:
    explicit constexpr bidirectional_vector(construct_allocated_t,
        size_type alloc_size, allocator_type const& alloc = Alloc())
        : bidirectional_vector(alloc) {
        if (!alloc_size) {
            return;
        }

        if ((alloc_size - 1) > max_size()) [[unlikely]] {
            throw std::bad_array_new_length();
        }

        data_ = alloc_traits::allocate(tail_.allocator, alloc_size);
        data_end_ = data_ + alloc_size;
        front_ = data_ + alloc_size / 2;
        tail_.back = front_;
    }

    template <std::input_iterator It, std::sentinel_for<It> S>
    requires std::is_reference_v<std::iter_reference_t<It>>
    constexpr void destroy(It first, S last) noexcept {
        for (; first != last; ++first) {
            alloc_traits::destroy(tail_.allocator, std::addressof(*first));
        }
    }

    template <std::ranges::input_range R>
    requires std::is_reference_v<std::ranges::range_reference_t<R>>
    constexpr void destroy(R&& range) noexcept {
        destroy(std::ranges::begin(range), std::ranges::end(range));
    }

    constexpr void append(size_t count, const_reference value) {
        if (auto const remaining = capacity() - size(); remaining < count) {
            grow_at_least(count - remaining);
        }

        uninitialized_append(count, value);
    }

    constexpr void prepend(size_t count, const_reference value) {
        if (auto const remaining = capacity() - size(); remaining < count) {
            grow_at_least(count - remaining);
        }

        uninitialized_prepend(count, value);
    }

    template <std::input_iterator It, std::sentinel_for<It> S>
    constexpr void append(It first, S last) {
        for (; first != last; ++first) {
            emplace_back(*first);
        }
    }

    template <std::input_iterator It, std::sentinel_for<It> S>
    constexpr void prepend(It first, S last) {
        for (auto pos = crend(); first != last; ++first) {
            pos = emplace(pos, *first);
        }
    }

    template <std::forward_iterator It, std::sentinel_for<It> S>
    constexpr void append(It first, S last) {
        auto const input_size = std::ranges::distance(first, last);
        if (auto const remaining = capacity() - size();
            std::cmp_less(remaining, input_size)) {
            grow_at_least(input_size - remaining);
        }

        uninitialized_append(first, last);
    }

    template <std::forward_iterator It, std::sentinel_for<It> S>
    constexpr void prepend(It first, S last) {
        auto const input_size = std::ranges::distance(first, last);
        if (auto const remaining = capacity() - size();
            std::cmp_less(remaining, input_size)) {
            grow_at_least(input_size - remaining);
        }

        uninitialized_prepend(first, last);
    }

    template <std::forward_iterator It, std::sentinel_for<It> S>
    constexpr void uninitialized_append(It first, S last) {
        // Iterators may throw
        assert(std::cmp_greater_equal(
            capacity() - size(), std::ranges::distance(first, last)));
        auto const input_size = std::ranges::distance(first, last);
#if defined(__clang_major__) && __clang_major__ <= 14
        auto const _segments =
            appending_segments(static_cast<size_type>(input_size));
        auto const frontend = _segments.first;
        auto const backend = _segments.second;
#else
        auto const [frontend, backend] =
            appending_segments(static_cast<size_type>(input_size));
#endif
        auto const typical_path = [&frontend, this](auto first, auto last) {
            auto dst = frontend.data();
            BV_ON_SCOPE_FAILED {
                --dst;
                for (auto ptr = frontend.data(); ptr != dst;) {
                    alloc_traits::destroy(tail_.allocator, ptr++);
                    if (ptr == buffer_end_address()) {
                        ptr = buffer_begin_address();
                    }
                }
            };

            for (; first != last; ++first) {
                alloc_traits::construct(tail_.allocator, dst++, *first);
                if (dst == buffer_end_address()) {
                    dst = buffer_begin_address();
                }
            }
        };

        if (std::is_constant_evaluated()) {
            typical_path(first, last);
        } else if constexpr (requires {
                                 details::to_initialization_src_address<
                                     value_type>(first);
                             }) {
            auto* const pdata =
                details::to_initialization_src_address<value_type>(first);
            memcpy(frontend.data(), pdata, frontend.size_bytes());
            memcpy(
                backend.data(), pdata + frontend.size(), backend.size_bytes());
        } else {
            typical_path(first, last);
        }

        if constexpr (std::same_as<decltype(buffer_begin()),
                          decltype(buffer_begin_address())>) {
            tail_.back = std::to_address(backend.end());
        } else {
            tail_.back = buffer_begin() +
                (std::to_address(backend.end()) - buffer_begin_address());
        }
    }

    template <std::forward_iterator It, std::sentinel_for<It> S>
    constexpr void uninitialized_prepend(It first, S last) {
        auto const input_size = std::ranges::distance(first, last);
#if defined(__clang_major__) && __clang_major__ <= 14
        auto const _segments =
            prepending_segments(static_cast<size_type>(input_size));
        auto const frontend = _segments.first;
        auto const backend = _segments.second;
#else
        auto const [frontend, backend] =
            prepending_segments(static_cast<size_type>(input_size));
#endif
        auto const typical_path = [&frontend, this](auto first, auto last) {
            auto dst = frontend.data();
            BV_ON_SCOPE_FAILED {
                --dst;
                for (auto ptr = frontend.data(); ptr != dst;) {
                    alloc_traits::destroy(tail_.allocator, ptr++);
                    if (ptr == buffer_end_address()) {
                        dst = buffer_begin_address();
                    }
                }
            };

            for (; first != last; ++first) {
                alloc_traits::construct(tail_.allocator, dst++, *first);
                if (dst == buffer_end_address()) {
                    dst = buffer_begin_address();
                }
            }
        };

        if (std::is_constant_evaluated()) {
            typical_path(first, last);
        } else if constexpr (requires {
                                 details::to_initialization_src_address<
                                     value_type>(first);
                             }) {
            auto const* pdata =
                details::to_initialization_src_address<value_type>(first);
            memcpy(frontend.data(), pdata, frontend.size_bytes());
            memcpy(
                backend.data(), pdata + frontend.size(), backend.size_bytes());
        } else {
            typical_path(first, last);
        }

        if constexpr (std::same_as<decltype(buffer_begin()),
                          decltype(buffer_begin_address())>) {
            front_ = frontend.data();
        } else {
            front_ =
                buffer_begin() + (frontend.data() - buffer_begin_address());
        }
    }

    constexpr void uninitialized_append(size_type count) noexcept(
        std::is_nothrow_default_constructible_v<value_type>) {
        assert(capacity() - size() >= count);
#if defined(__clang_major__) && __clang_major__ <= 14
        auto const _segments = appending_segments(count);
        auto const frontend = _segments.first;
        auto const backend = _segments.second;
#else
        auto const [frontend, backend] = appending_segments(count);
#endif
        auto dst = frontend.data();
        BV_ON_SCOPE_FAILED {
            --dst;
            for (auto ptr = frontend.data(); ptr != dst;) {
                alloc_traits::destroy(tail_.allocator, ptr++);
                if (ptr == buffer_end_address()) {
                    ptr = buffer_begin_address();
                }
            }
        };

        for (; count > 0; --count) {
            alloc_traits::construct(tail_.allocator, dst++);
            if (dst == buffer_end_address()) {
                dst = buffer_begin_address();
            }
        }

        if constexpr (std::same_as<decltype(buffer_begin()),
                          decltype(buffer_begin_address())>) {
            tail_.back = std::to_address(backend.end());
        } else {
            tail_.back = buffer_begin() +
                (std::to_address(backend.end()) - buffer_begin_address());
        }
    }

    constexpr void uninitialized_prepend(size_type count) noexcept(
        std::is_nothrow_default_constructible_v<value_type>) {
        assert(capacity() - size() >= count);
#if defined(__clang_major__) && __clang_major__ <= 14
        auto const _segments = prepending_segments(count);
        auto const frontend = _segments.first;
        auto const backend = _segments.second;
#else
        auto const [frontend, backend] = prepending_segments(count);
#endif
        auto dst = frontend.data();
        BV_ON_SCOPE_FAILED {
            --dst;
            for (auto ptr = frontend.data(); ptr != dst;) {
                alloc_traits::destroy(tail_.allocator, ptr++);
                if (ptr == buffer_end_address()) {
                    ptr = buffer_begin_address();
                }
            }
        };

        for (; count > 0; --count) {
            alloc_traits::construct(tail_.allocator, dst++);
            if (dst == buffer_end_address()) {
                dst = buffer_begin_address();
            }
        }

        if constexpr (std::same_as<decltype(buffer_begin()),
                          decltype(buffer_begin_address())>) {
            front_ = frontend.data();
        } else {
            front_ =
                buffer_begin() + (frontend.data() - buffer_begin_address());
        }
    }

    constexpr void
    uninitialized_append(size_type count, const_reference value) noexcept(
        std::is_nothrow_copy_constructible_v<value_type>) {
        assert(capacity() - size() >= count);
#if defined(__clang_major__) && __clang_major__ <= 14
        auto const _segments = appending_segments(count);
        auto const frontend = _segments.first;
        auto const backend = _segments.second;
#else
        auto const [frontend, backend] = appending_segments(count);
#endif
        auto dst = frontend.data();
        BV_ON_SCOPE_FAILED {
            --dst;
            for (auto ptr = frontend.data(); ptr != dst;) {
                alloc_traits::destroy(tail_.allocator, ptr++);
                if (ptr == buffer_end_address()) {
                    ptr = buffer_begin_address();
                }
            }
        };

        for (; count > 0; --count) {
            alloc_traits::construct(tail_.allocator, dst++, value);
            if (dst == buffer_end_address()) {
                dst = buffer_begin_address();
            }
        }

        if constexpr (std::same_as<decltype(buffer_begin()),
                          decltype(buffer_begin_address())>) {
            tail_.back = std::to_address(backend.end());
        } else {
            tail_.back = buffer_begin() +
                (std::to_address(backend.end()) - buffer_begin_address());
        }
    }

    constexpr void
    uninitialized_prepend(size_type count, const_reference value) noexcept(
        std::is_nothrow_copy_constructible_v<value_type>) {
        assert(capacity() - size() >= count);
#if defined(__clang_major__) && __clang_major__ <= 14
        auto const _segments = prepending_segments(count);
        auto const frontend = _segments.first;
        auto const backend = _segments.second;
#else
        auto const [frontend, backend] = prepending_segments(count);
#endif
        auto dst = frontend.data();
        BV_ON_SCOPE_FAILED {
            --dst;
            for (auto ptr = frontend.data(); ptr != dst;) {
                alloc_traits::destroy(tail_.allocator, ptr++);
                if (ptr == buffer_end_address()) {
                    ptr = buffer_begin_address();
                }
            }
        };

        for (; count > 0; --count) {
            alloc_traits::construct(tail_.allocator, dst++, value);
            if (dst == buffer_end_address()) {
                dst = buffer_begin_address();
            }
        }

        if constexpr (std::same_as<decltype(buffer_begin()),
                          decltype(buffer_begin_address())>) {
            front_ = frontend.data();
        } else {
            front_ =
                buffer_begin() + (frontend.data() - buffer_begin_address());
        }
    }

    template <std::input_iterator It, std::sentinel_for<It> S>
    constexpr void assign_impl(It first, S last) {
        clear();
        append(std::move(first), std::move(last));
    }

    template <std::forward_iterator It, std::sentinel_for<It> S>
    constexpr void assign_impl(It first, S last) {
        auto const count = std::ranges::distance(first, last);
        auto const typical_path = [&]() {
            auto const to_assign = std::ranges::distance(*this);
            auto const [continued, out_it] = std::ranges::copy_n(
                first, std::min<difference_type>(to_assign, count), begin());
            (void)out_it;
            if (continued != last) {
                uninitialized_append(continued, last);
            } else {
                auto const destroy_count = to_assign - count;
                destroy(rbegin(), rbegin() + destroy_count);
                tail_.back = (end() - destroy_count).ptr();
            }
        };

        if (auto const remaining = capacity() - size();
            std::cmp_greater(count, size()) &&
            std::cmp_less(remaining, count)) {
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(count - remaining, allocation_size()),
                tail_.allocator);
            assert(std::cmp_greater_equal(copy.capacity(), count));
            copy.uninitialized_append(std::move(first), std::move(last));
            swap(copy);
        } else if (std::is_constant_evaluated()) {
            typical_path();
        } else if constexpr (requires {
                                 details::to_assignment_src_address<value_type>(
                                     first);
                             }) {
            auto const [frontend, backend] = segments();
            auto const input_bytes = static_cast<size_t>(count) * sizeof(T);
            auto const front_bytes =
                std::min(frontend.size_bytes(), input_bytes);
            auto const back_bytes =
                std::min(backend.size_bytes(), input_bytes - front_bytes);

            auto const* src =
                details::to_assignment_src_address<value_type>(first);
            memcpy(frontend.data(), src, front_bytes);
            memcpy(backend.data(), src + frontend.size(), back_bytes);
            if (auto const assigned = frontend.size() + backend.size();
                std::cmp_greater(count, assigned)) {
                uninitialized_append(first + assigned, last);
            } else {
                auto const destroy_count = assigned - count;
                destroy(rbegin(), rbegin() + destroy_count);
                tail_.back = (end() - destroy_count).ptr();
            }
        } else {
            typical_path();
        }
    }

    template <std::input_iterator It, std::sentinel_for<It> S>
    constexpr iterator insert_impl(const_iterator pos, It first, S last) {
        auto const idx = pos - cbegin();
        for (; first != last; ++first) {
            pos = emplace(pos, *first) + 1;
        }

        return begin() + idx;
    }

    template <std::input_iterator It, std::sentinel_for<It> S>
    constexpr reverse_iterator insert_impl(
        const_reverse_iterator pos, It first, S last) {
        for (; first != last; ++first) {
            // don't increment pos, iterator order is preserved
            pos = emplace(pos, *first);
        }

        return pos;
    }

    template <std::forward_iterator It, std::sentinel_for<It> S>
    constexpr iterator insert_impl(const_iterator pos, It first, S last) {
        auto const count = std::ranges::distance(first, last);
        if (!count) {
            return iterator(pos);
        }

        if (pos == end()) {
            auto const idx = pos - cbegin();
            append(first, last);
            return begin() + idx;
        }

        if (auto const remaining = capacity() - size();
            std::cmp_less(remaining, count)) {
            auto const idx = pos - cbegin();
            auto const insufficiency =
                static_cast<size_type>(count - remaining);
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(insufficiency, allocation_size()),
                tail_.allocator);
            auto [frontend, backend] = segments();
            copy.uninitialized_append(first, last);
            copy.uninitialized_prepend(std::make_move_iterator(begin()),
                std::make_move_iterator(iterator(pos)));
            copy.uninitialized_append(std::make_move_iterator(iterator(pos)),
                std::make_move_iterator(end()));
            this->swap(copy);
            return begin() + idx;
        } else {
            auto const idx = pos - cbegin();
            uninitialized_append(first, last);
            std::ranges::rotate(begin() + idx, end() - count, end());
            return begin() + idx;
        }
    }

    template <std::forward_iterator It, std::sentinel_for<It> S>
    constexpr reverse_iterator insert_impl(
        const_reverse_iterator pos, It first, S last) {
        auto const count = std::ranges::distance(first, last);
        if (!count) {
            return reverse_iterator(pos);
        }

        if (pos == rend()) {
            auto const ridx = pos - crbegin();
            prepend(first, last);
            return rbegin() + ridx;
        }

        if (auto const remaining = capacity() - size();
            std::cmp_less(remaining, count)) {
            auto const ridx = pos - crbegin();
            auto const insufficiency =
                static_cast<size_type>(count - remaining);
            bidirectional_vector copy(construct_allocated,
                calculate_allocation(insufficiency, allocation_size()),
                tail_.allocator);
            auto [frontend, backend] = segments();
            copy.uninitialized_append(first, last);
            copy.uninitialized_prepend(std::make_move_iterator(begin()),
                std::make_move_iterator(iterator(*this, pos.ptr())));
            copy.uninitialized_append(
                std::make_move_iterator(iterator(*this, pos.ptr())),
                std::make_move_iterator(end()));
            this->swap(copy);
            return rbegin() + ridx;
        } else {
            auto const ridx = pos - crbegin();
            uninitialized_prepend(first, last);
            std::ranges::rotate(rbegin() + ridx, rend() - count, rend());
            return rbegin() + ridx;
        }
    }

    [[nodiscard]] static constexpr bool in_range(
        std::span<T const> super, T const* sub) noexcept {
        return !super.empty() && sub >= super.data() &&
            sub < std::to_address(super.end());
    }

    [[nodiscard]] static constexpr bool subspan_of(
        std::span<T const> super, std::span<T const> sub) noexcept {
        return sub.data() >= super.data() &&
            std::to_address(sub.end()) <= std::to_address(super.end());
    }

    [[nodiscard]] constexpr size_type allocation_size() const noexcept {
        if (std::is_constant_evaluated()) {
            if (!data_) {
                return 0u;
            }
        }

        return data_end_ - data_;
    }

    [[nodiscard]] constexpr pointer buffer_begin() const noexcept {
        return data_;
    }

    [[nodiscard]] constexpr pointer buffer_end() const noexcept {
        return data_end_;
    }

    [[nodiscard]] constexpr T* buffer_begin_address() const noexcept {
        return std::to_address(data_);
    }

    [[nodiscard]] constexpr T* buffer_end_address() const noexcept {
        return std::to_address(data_end_);
    }

    [[nodiscard]] constexpr T* front_address() const noexcept {
        return std::to_address(front_);
    }

    [[nodiscard]] constexpr T* back_address() const noexcept {
        return std::to_address(tail_.back);
    }

    [[nodiscard]] constexpr bool is_segmented() const noexcept {
        if (std::is_constant_evaluated()) {
            if (empty()) {
                return false;
            }
        }

        return tail_.back < front_;
    }

    [[nodiscard]] constexpr auto segments() const noexcept {
        auto const segmented = is_segmented();
        auto const front_end =
            segmented ? buffer_end_address() : back_address();
        auto const back_begin =
            segmented ? buffer_begin_address() : back_address();
        return std::pair(std::span(front_address(), front_end),
            std::span(back_begin, back_address()));
    }

    [[nodiscard]] constexpr auto split_range(
        const_iterator first, const_iterator last) const noexcept {
        auto *pfirst = const_cast<T*>(to_address(first)),
             *plast = const_cast<T*>(to_address(last));
        auto const [frontend, backend] = segments();
        auto const cmp = (plast < pfirst) - (pfirst < plast);
        if (cmp == 0) {
            return std::pair(
                std::span(pfirst, plast), std::span(pfirst, plast));
        }

        if (cmp < 0) {
            std::span const to_split(pfirst, plast);
            assert(subspan_of(frontend, to_split) !=
                subspan_of(backend, to_split));

            auto const at_front = subspan_of(frontend, to_split);
            auto const fsize = at_front ? to_split.size() : 0u;
            auto const fptr =
                at_front ? to_split.data() : std::to_address(frontend.end());
            auto const bsize = at_front ? 0u : to_split.size();
            auto const bptr = at_front ? backend.data() : to_split.data();
            return std::pair(std::span(fptr, fsize), std::span(bptr, bsize));
        }

        auto result = std::pair(std::span(pfirst, buffer_end_address()),
            std::span(buffer_begin_address(), plast));
        assert(subspan_of(frontend, result.first) ==
            subspan_of(backend, result.second));
        return result;
    }

    [[nodiscard]] constexpr auto split_range(const_reverse_iterator first,
        const_reverse_iterator last) const noexcept {
        return split_range(last.base(), first.base());
    }

    [[nodiscard]] constexpr bool is_contiguously_appendable(
        size_type count) const noexcept {
        auto const back =
            tail_.back == buffer_end() ? buffer_begin() : tail_.back;
        auto const write_end = is_segmented() || tail_.back == buffer_end()
            ? front_
            : buffer_end();
        return write_end - back >= static_cast<difference_type>(count);
    }

    [[nodiscard]] constexpr bool is_contiguously_prependable(
        size_type count) const noexcept {
        auto const write_end = is_segmented() ? tail_.back + 1 : buffer_begin();
        return front_ - write_end >= static_cast<difference_type>(count);
    }

    [[nodiscard]] constexpr auto prepending_segments(
        size_type count) const noexcept {
        assert(capacity() >= count + size());
        if (is_contiguously_prependable(count)) {
            auto* const begin = std::to_address(front_ - count);
            return std::pair(std::span(begin, count), std::span(begin, begin));
        }

        std::span const backend(buffer_begin_address(), front_address());
        std::span const frontend(
            buffer_end_address() - (count - backend.size()),
            buffer_end_address());
        return std::pair(frontend, backend);
    }

    [[nodiscard]] constexpr auto appending_segments(
        size_type count) const noexcept {
        assert(capacity() >= count + size());
        if (is_contiguously_appendable(count)) {
            auto const back =
                tail_.back == buffer_end() ? buffer_begin() : tail_.back;
            auto* end = std::to_address(back + count);
            return std::pair(
                std::span(std::to_address(back), end), std::span(end, end));
        }

        std::span const frontend(back_address(), buffer_end_address());
        std::span const backend(buffer_begin_address(),
            std::to_address(buffer_begin() + (count - frontend.size())));
        return std::pair(frontend, backend);
    }

    /**
     * Calculate the next allocation size
     *
     * @param delta - The minimum elements to add, EXCLUDING the additional
     * sentinel element
     */
    static constexpr size_type calculate_allocation(
        size_type delta, size_type current_allocation = 0) noexcept {
        constexpr size_type cache_line = 64;
        constexpr size_type min_elements = cache_line / sizeof(T);
        auto const target =
            current_allocation + delta + (current_allocation == 0);
        auto const new_cap = std::max(
            current_allocation + (current_allocation >> 1), min_elements);
        return std::max(new_cap, target);
    }

    /**
     * Grows the allocated buffer;
     *
     * @param num - The minimum elements to add to the current capacity
     */
    constexpr void grow_at_least(size_type num) {
        grow_to(calculate_allocation(num, allocation_size()));
    }

    /**
     * Grows the allocated buffer to the requested size
     *
     * @param new_cap - The exact number of elements, INCLUDING the additional
     * sentinel element
     */
    constexpr void grow_to(size_type new_cap) {
        assert(new_cap > allocation_size());
        auto const [frontend, backend] = segments();
        bidirectional_vector copy(
            construct_allocated, new_cap, tail_.allocator);
        copy.uninitialized_append(std::make_move_iterator(frontend.begin()),
            std::make_move_iterator(frontend.end()));
        copy.uninitialized_append(std::make_move_iterator(backend.begin()),
            std::make_move_iterator(backend.end()));
        swap(copy);
    }

    constexpr void destroy() noexcept {
        if (data_) {
            auto const [frontend, backend] = segments();
            destroy(frontend);
            destroy(backend);
            alloc_traits::deallocate(tail_.allocator, data_, data_end_ - data_);
            data_ = nullptr;
        }

        front_ = nullptr;
        tail_.back = nullptr;
        data_end_ = nullptr;
    }

    constexpr bool in_range(const_pointer ptr) const noexcept {
        return is_segmented() ? ptr >= front_ || ptr <= tail_.back
                              : ptr >= front_ && ptr <= tail_.back;
    }

    constexpr difference_type to_index(const_pointer ptr) const noexcept {
        assert(in_range(ptr));
        auto const from_front = ptr - front_;
        return from_front < 0
            ? from_front + static_cast<difference_type>(allocation_size())
            : from_front;
    }

    pointer data_;
    pointer data_end_;
    pointer front_;
    // There is a weird edge case with no_unique_address
    // that triggers when inheritance is involved
    // Ensuring that no_unique_address member doesn't overlap
    // with bidirectional_vector is the only way around it.
    struct tail_t {
        pointer back;
        [[no_unique_address]] Alloc allocator;
    } tail_;
};

// TODO: improve iterator design
template <typename T, details::container_allocator_for<T> Alloc>
template <bool IsConst>
class bidirectional_vector<T, Alloc>::iterator_t {
    using stored_pointer = typename bidirectional_vector::pointer;

    friend bidirectional_vector;
    using underlying_type = std::conditional_t<IsConst, T const, T>;
    constexpr iterator_t(
        bidirectional_vector const& buffer, stored_pointer ptr) noexcept
        : buffer_(std::addressof(buffer))
        , ptr_(buffer.is_segmented() && ptr == buffer.buffer_end()
                  ? buffer.buffer_begin()
                  : ptr) {}

    constexpr iterator_t(iterator_t<!IsConst> other) noexcept
    requires (!IsConst)
        : buffer_(other.buffer_)
        , ptr_(other.ptr_) {}

public:
    using difference_type = typename bidirectional_vector::difference_type;
    using value_type = T;
    using pointer = underlying_type*;
    using reference = underlying_type&;
    using iterator_category = std::random_access_iterator_tag;
    using iterator_concept = std::random_access_iterator_tag;
    constexpr iterator_t() noexcept = default;
    constexpr iterator_t(iterator_t<!IsConst> other) noexcept
    requires IsConst
        : buffer_(other.buffer_)
        , ptr_(other.ptr_) {}
    constexpr iterator_t(iterator_t const&) noexcept = default;
    constexpr iterator_t& operator=(iterator_t const&) noexcept = default;

    [[nodiscard]] constexpr underlying_type* operator->() const noexcept {
        return std::to_address(ptr_);
    }
    [[nodiscard]] constexpr underlying_type& operator*() const noexcept {
        return *ptr_;
    }

    constexpr iterator_t& operator++() noexcept {
        if (++ptr_ == buffer_->buffer_end() && buffer_->is_segmented()) {
            ptr_ = buffer_->buffer_begin();
        }

        return *this;
    }

    constexpr iterator_t operator++(int) noexcept {
        auto prev = *this;
        ++*this;
        return prev;
    }

    constexpr iterator_t& operator--() noexcept {
        auto const ptr =
            ptr_ == buffer_->buffer_begin() && buffer_->is_segmented()
            ? buffer_->buffer_end()
            : ptr_;
        ptr_ = ptr - 1;
        return *this;
    }

    constexpr iterator_t operator--(int) noexcept {
        auto prev = *this;
        --*this;
        return prev;
    }

    constexpr iterator_t& operator+=(difference_type offset) noexcept {
        if (offset == 0) {
            return *this;
        }

        if (offset < 0) {
            return *this -= -offset;
        }

        auto const to_end = buffer_->buffer_end() - ptr_;
        auto const shift = !buffer_->is_segmented() || offset < to_end
            ? 0
            : static_cast<difference_type>(buffer_->allocation_size());
        ptr_ += (offset - shift);
        return *this;
    }

    constexpr iterator_t& operator-=(difference_type offset) noexcept {
        if (offset == 0) {
            return *this;
        }

        if (offset < 0) {
            return *this += -offset;
        }

        auto const to_begin = ptr_ - buffer_->buffer_begin();
        auto const shift = !buffer_->is_segmented() || offset <= to_begin
            ? 0
            : static_cast<difference_type>(buffer_->allocation_size());
        ptr_ -= (offset - shift);
        return *this;
    }

    [[nodiscard]] constexpr underlying_type& operator[](
        difference_type offset) const noexcept {
        auto copy = *this;
        copy += offset;
        return *copy;
    }

    template <bool O>
    [[nodiscard]] friend constexpr bool operator==(
        iterator_t const& lhs, iterator_t<O> const& rhs) noexcept {
        return lhs.equals(rhs);
    }

    template <bool O>
    [[nodiscard]] friend constexpr auto operator<=>(
        iterator_t const& lhs, iterator_t<O> const& rhs) noexcept {
        return lhs.compare(rhs);
    }

    [[nodiscard]] friend constexpr iterator_t operator+(
        iterator_t const& self, difference_type offset) {
        auto copy = self;
        copy += offset;
        return copy;
    }

    [[nodiscard]] friend constexpr iterator_t operator+(
        difference_type offset, iterator_t const& self) {
        auto copy = self;
        copy += offset;
        return copy;
    }

    [[nodiscard]] friend constexpr iterator_t operator-(
        iterator_t const& self, difference_type offset) {
        auto copy = self;
        copy -= offset;
        return copy;
    }

    template <bool O>
    [[nodiscard]] friend constexpr difference_type operator-(
        iterator_t const& lhs, iterator_t<O> const& rhs) {
        return lhs.difference(rhs);
    }

    [[nodiscard]] friend constexpr auto to_address(
        iterator_t const& self) noexcept {
        return self.operator->();
    }

private:
    template <bool O>
    [[nodiscard]] constexpr bool equals(
        iterator_t<O> const& other) const noexcept {
        auto const left = buffer_ && ptr_ == buffer_->buffer_end()
            ? buffer_->buffer_begin()
            : ptr_;
        auto const right = buffer_ && other.ptr_ == buffer_->buffer_end()
            ? buffer_->buffer_begin()
            : other.ptr_;
        return left == right;
    }

    template <bool O>
    [[nodiscard]] constexpr auto compare(
        iterator_t<O> const& other) const noexcept {
        auto const result = to_distance() <=> other.to_distance();
        auto const parent = buffer_ <=> other.buffer_;
        return parent == 0 ? result : parent;
    }

    template <bool O>
    [[nodiscard]] constexpr auto difference(
        iterator_t<O> const& other) const noexcept {
        if (!buffer_) {
            return static_cast<difference_type>(0);
        }

        return to_distance() - other.to_distance();
    }

    [[nodiscard]] constexpr decltype(auto) ptr() const noexcept {
        return (ptr_);
    }

    [[nodiscard]] constexpr auto in_range() const noexcept {
        assert(buffer_);
        return buffer_->in_range(ptr_);
    }

    [[nodiscard]] constexpr auto to_index() const noexcept {
        assert(buffer_);
        return buffer_->to_index(ptr_);
    }

    [[nodiscard]] constexpr auto to_distance() const noexcept {
        if (!buffer_) {
            return static_cast<difference_type>(0);
        }

        if (in_range()) {
            return to_index();
        }

        return ptr_ < buffer_->front_
            ? static_cast<difference_type>(ptr_ - buffer_->front_)
            : static_cast<difference_type>(ptr_ - buffer_->buffer_end()) +
                static_cast<difference_type>(
                    buffer_->buffer_begin() - buffer_->front_);
    }

    bidirectional_vector const* buffer_ = nullptr;
    stored_pointer ptr_ = nullptr;
};

template <typename T, details::container_allocator_for<T> Alloc>
template <bool IsConst>
class bidirectional_vector<T, Alloc>::reverse_iterator_t {
    using stored_pointer = typename bidirectional_vector::pointer;
    friend bidirectional_vector;
    using underlying_type = std::conditional_t<IsConst, T const, T>;
    constexpr reverse_iterator_t(
        bidirectional_vector const& buffer, stored_pointer ptr) noexcept
        : buffer_(std::addressof(buffer))
        , ptr_(buffer.is_segmented() && ptr == buffer.buffer_end()
                  ? buffer.buffer_begin()
                  : ptr) {}

    constexpr reverse_iterator_t(reverse_iterator_t<!IsConst> other) noexcept
    requires (!IsConst)
        : buffer_(other.buffer_)
        , ptr_(other.ptr_) {}

public:
    using difference_type = typename bidirectional_vector::difference_type;
    using value_type = T;
    using pointer = underlying_type*;
    using reference = underlying_type&;
    using iterator_category = std::random_access_iterator_tag;
    using iterator_concept = std::random_access_iterator_tag;
    constexpr reverse_iterator_t() noexcept = default;
    constexpr reverse_iterator_t(reverse_iterator_t<!IsConst> other) noexcept
    requires IsConst
        : buffer_(other.buffer_)
        , ptr_(other.ptr_) {}
    constexpr reverse_iterator_t(reverse_iterator_t const&) noexcept = default;
    constexpr reverse_iterator_t& operator=(
        reverse_iterator_t const&) noexcept = default;

    [[nodiscard]] constexpr iterator_t<IsConst> base() const noexcept {
        return buffer_ ? iterator_t<IsConst>(*buffer_, ptr_)
                       : iterator_t<IsConst>();
    }

    [[nodiscard]] constexpr underlying_type* operator->() const noexcept {
        return std::to_address(ptr_ - 1);
    }

    [[nodiscard]] constexpr underlying_type& operator*() const noexcept {
        return ptr_[-1];
    }

    constexpr reverse_iterator_t& operator++() noexcept {
        if (--ptr_ == buffer_->buffer_begin() && buffer_->is_segmented()) {
            ptr_ = buffer_->buffer_end();
        }

        return *this;
    }

    constexpr reverse_iterator_t operator++(int) noexcept {
        auto prev = *this;
        ++*this;
        return prev;
    }

    constexpr reverse_iterator_t& operator--() noexcept {
        auto ptr =
            ptr_ == buffer_->buffer_end() ? buffer_->buffer_begin() : ptr_;
        ptr_ = ptr + 1;
        return *this;
    }

    constexpr reverse_iterator_t operator--(int) noexcept {
        auto prev = *this;
        --*this;
        return prev;
    }

    constexpr reverse_iterator_t& operator+=(difference_type offset) noexcept {
        if (offset == 0) {
            return *this;
        }

        if (offset < 0) {
            return *this -= -offset;
        }

        auto const to_begin = ptr_ - buffer_->buffer_begin();
        auto const shift = !buffer_->is_segmented() || offset < to_begin
            ? 0
            : static_cast<difference_type>(buffer_->allocation_size());
        ptr_ -= (offset - shift);
        return *this;
    }

    constexpr reverse_iterator_t& operator-=(difference_type offset) noexcept {
        if (offset == 0) {
            return *this;
        }

        if (offset < 0) {
            return *this += -offset;
        }

        auto const to_end = buffer_->buffer_end() - ptr_;
        auto const shift = !buffer_->is_segmented() || offset <= to_end
            ? 0
            : static_cast<difference_type>(buffer_->allocation_size());
        ptr_ += (offset - shift);
        return *this;
    }

    [[nodiscard]] constexpr underlying_type& operator[](
        difference_type offset) const noexcept {
        auto copy = *this;
        copy += offset;
        return *copy;
    }

    template <bool O>
    [[nodiscard]] friend constexpr bool operator==(
        reverse_iterator_t const& lhs,
        reverse_iterator_t<O> const& rhs) noexcept {
        return lhs.equals(rhs);
    }

    template <bool O>
    [[nodiscard]] friend constexpr auto operator<=>(
        reverse_iterator_t const& lhs,
        reverse_iterator_t<O> const& rhs) noexcept {
        return lhs.compare(rhs);
    }

    [[nodiscard]] friend constexpr reverse_iterator_t operator+(
        reverse_iterator_t const& self, difference_type offset) {
        auto copy = self;
        copy += offset;
        return copy;
    }

    [[nodiscard]] friend constexpr reverse_iterator_t operator+(
        difference_type offset, reverse_iterator_t const& self) {
        auto copy = self;
        copy += offset;
        return copy;
    }

    [[nodiscard]] friend constexpr reverse_iterator_t operator-(
        reverse_iterator_t const& self, difference_type offset) {
        auto copy = self;
        copy -= offset;
        return copy;
    }

    template <bool O>
    [[nodiscard]] friend constexpr difference_type operator-(
        reverse_iterator_t const& lhs, reverse_iterator_t<O> const& rhs) {
        return lhs.difference(rhs);
    }

    [[nodiscard]] friend constexpr auto to_address(
        reverse_iterator_t const& self) noexcept {
        return self.operator->();
    }

private:
    template <bool O>
    [[nodiscard]] constexpr bool equals(
        reverse_iterator_t<O> const& other) const noexcept {
        auto const left = buffer_ && ptr_ == buffer_->buffer_begin()
            ? buffer_->buffer_end()
            : ptr_;
        auto const right = buffer_ && other.ptr_ == buffer_->buffer_begin()
            ? buffer_->buffer_end()
            : other.ptr_;
        return left == right;
    }

    template <bool O>
    [[nodiscard]] constexpr auto compare(
        reverse_iterator_t<O> const& other) const noexcept {
        auto const result = to_distance() <=> other.to_distance();
        auto const parent = buffer_ <=> other.buffer_;
        return parent == 0 ? result : parent;
    }

    template <bool O>
    [[nodiscard]] constexpr auto difference(
        reverse_iterator_t<O> const& other) const noexcept {
        if (!buffer_) {
            return static_cast<difference_type>(0);
        }

        return to_distance() - other.to_distance();
    }

    [[nodiscard]] constexpr auto in_range() const noexcept {
        assert(buffer_);
        return buffer_->in_range(ptr_);
    }

    [[nodiscard]] constexpr auto to_index() const noexcept {
        assert(buffer_);
        return static_cast<difference_type>(buffer_->size()) -
            buffer_->to_index(ptr_);
    }

    [[nodiscard]] constexpr auto to_distance() const noexcept {
        if (!buffer_) {
            return static_cast<difference_type>(0);
        }

        if (in_range()) {
            return to_index();
        }

        return ptr_ > buffer_->tail_.back
            ? static_cast<difference_type>(buffer_->tail_.back - ptr_)
            : static_cast<difference_type>(buffer_->buffer_begin() - ptr_) +
                static_cast<difference_type>(
                    buffer_->tail_.back - buffer_->buffer_end());
    }

    [[nodiscard]] constexpr decltype(auto) ptr() const noexcept {
        return (ptr_);
    }

    bidirectional_vector const* buffer_ = nullptr;
    stored_pointer ptr_ = nullptr;
};

template <typename T, typename Alloc>
[[nodiscard]] constexpr bool operator==(
    bidirectional_vector<T, Alloc> const& left,
    bidirectional_vector<T, Alloc> const& right) {
    return std::ranges::equal(left, right);
}

template <std::three_way_comparable T, typename Alloc>
[[nodiscard]] constexpr auto operator<=>(
    bidirectional_vector<T, Alloc> const& left,
    bidirectional_vector<T, Alloc> const& right) {
    return std::lexicographical_compare_three_way(left.begin(), left.end(),
        right.begin(), right.end(),
        [](T const& left, T const& right) { return left <=> right; });
}

template <typename T, typename Alloc>
requires (!std::three_way_comparable<T>) &&
    requires(T const& val) { val < val ? true : false; }
[[nodiscard]] constexpr auto operator<=>(
    bidirectional_vector<T, Alloc> const& left,
    bidirectional_vector<T, Alloc> const& right) {
    return std::lexicographical_compare_three_way(left.begin(), left.end(),
        right.begin(), right.end(), [](T const& left, T const& right) {
            if (left < right) {
                return std::weak_ordering::less;
            }

            if (right < left) {
                return std::weak_ordering::greater;
            }

            return std::weak_ordering::equivalent;
        });
}

namespace details {

template <typename It>
concept valid_deduced_iterator =
    std::input_iterator<It> && requires { typename std::iter_value_t<It>; };

template <typename Alloc, typename It>
concept allocator_for_iterator = valid_deduced_iterator<It> &&
    container_allocator_for<Alloc,
        typename std::iterator_traits<It>::value_type>;

template <valid_deduced_iterator It>
using default_allocator_for_iterator =
    std::allocator<typename std::iter_value_t<It>>;
} // namespace details

template <std::input_iterator It,
    details::allocator_for_iterator<It> Alloc =
        details::default_allocator_for_iterator<It>>
bidirectional_vector(It, It, Alloc = Alloc())
    -> bidirectional_vector<typename std::iter_value_t<It>, Alloc>;

} // namespace bv
#undef BV_ON_SCOPE_FAILED
#undef BV_LIFETIMEBOUND
#undef BV_REINITIALIZES
#undef BV_SCOPE_VAR_CONCAT
#undef BV_SCOPE_VAR_PRIMITIVE_CONCAT
