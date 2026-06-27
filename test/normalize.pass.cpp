// Copyright 2026 Bryan Wong

#include "bidirectional_vector.hpp"
#include "moveonly.h"

#include <cassert>
#include <random>
#include <ranges>
#include <utility>

constexpr bool test_empty() noexcept {
    bv::bidirectional_vector<int> empty;
    assert(empty.empty());
    {
        auto [front, back] = empty.contiguous_partition();
        assert(front.empty() && back.empty());
    }
    empty.normalize();
    {
        auto [front, back] = empty.contiguous_partition();
        assert(front.empty() && back.empty());
    }

    return true;
}

constexpr bool test_trivial_precontiguous() noexcept {
    auto iota = std::views::iota(0, 12);
    bv::bidirectional_vector<int> bv;
    bv.reserve(std::ranges::distance(iota) * 3); // overallocate
    bv.assign_range(iota);
    static_assert(noexcept(bv.normalize()));
    assert(!bv.empty() && bv.size() == 12);
    auto [front, back] = bv.contiguous_partition();
    assert(front.size() == bv.size());
    assert(back.empty());
    assert(std::ranges::equal(iota, front));
    bv.normalize();

    auto [front2, back2] = bv.contiguous_partition();
    assert(front2.size() == bv.size());
    assert(back2.empty());
    assert(front.data() == front2.data());
    assert(front.size() == front2.size());
    assert(std::ranges::equal(iota, front2));
    return true;
}

constexpr bool test_trivial_normalize(int size) noexcept {
    auto iota = std::views::iota(0, size);

    // iterator constructors are never contiguous on construction
    bv::bidirectional_vector<int> bv(iota.begin(), iota.end());
    static_assert(noexcept(bv.normalize()));
    assert(!bv.empty() && bv.size() == std::ranges::distance(iota));
    auto [front, back] = bv.contiguous_partition();
    assert(front.size() != bv.size());
    assert(front.size() + back.size() == bv.size());

    auto const old_size = bv.size();
    bv.normalize();

    auto [front2, back2] = bv.contiguous_partition();
    assert(bv.size() == old_size);
    assert(front2.size() == bv.size());
    assert(back2.empty());
    assert(std::ranges::equal(iota, front2));
    return true;
}

constexpr bool test_trivial_unbalanced_normalize(int size) noexcept {
    auto iota = std::views::iota(0, size);

    {
        bv::bidirectional_vector<int> bv(iota.begin(), iota.end());
        bv.erase(bv.rbegin(), bv.rbegin() + size / 4);
        assert(size - size / 4 == bv.size());
        auto const old_size = bv.size();
        bv.normalize();
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        assert(
            std::ranges::equal(std::views::iota(0, size - size / 4), front2));
    }

    {
        bv::bidirectional_vector<int> bv(iota.begin(), iota.end());
        bv.erase(bv.begin(), bv.begin() + size / 4);
        auto const old_size = bv.size();
        bv.normalize();
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        assert(std::ranges::equal(
            std::ranges::subrange(iota).next(size / 4), front2));
    }

    {
        bv::bidirectional_vector<int> bv(iota.begin(), iota.end());
        {
            auto const [front, back] = bv.contiguous_partition();
            if (front.size() < back.size()) {
                bv.erase(bv.end() - (back.size() - front.size()), bv.end());
            } else if (front.size() > back.size()) {
                bv.erase(bv.rend() - (front.size() - back.size()), bv.rend());
            }
        }

        {
            auto const [front, back] = bv.contiguous_partition();
            assert(front.size() == back.size());
        }

        auto const old_size = bv.size();
        bv.normalize();
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        assert(std::ranges::equal(
            std::views::iota(front2.front(), front2.back() + 1), front2));
    }

    return true;
}

constexpr bool test_nontrivial_precontiguous() noexcept {
    auto iota = std::views::iota(0, 12);
    bv::bidirectional_vector<MoveOnly> bv;
    bv.reserve(std::ranges::distance(iota) * 3); // overallocate
    bv.assign_range(iota);
    assert(!bv.empty() && bv.size() == 12);
    auto [front, back] = bv.contiguous_partition();
    assert(front.size() == bv.size());
    assert(back.empty());
    assert(std::ranges::equal(
        iota | std::views::transform([](auto val) { return MoveOnly(val); }),
        front));
    bv.normalize();

    auto [front2, back2] = bv.contiguous_partition();
    assert(front2.size() == bv.size());
    assert(back2.empty());
    assert(front.data() == front2.data());
    assert(front.size() == front2.size());
    assert(std::ranges::equal(
        iota | std::views::transform([](auto val) { return MoveOnly(val); }),
        front2));
    return true;
}

constexpr bool test_nontrivial_normalize(int size) noexcept {
    auto iota = std::views::iota(0, size);

    // iterator constructors are never contiguous on construction
    bv::bidirectional_vector<MoveOnly> bv(iota.begin(), iota.end());
    assert(!bv.empty() && bv.size() == std::ranges::distance(iota));
    auto [front, back] = bv.contiguous_partition();
    assert(front.size() != bv.size());
    assert(front.size() + back.size() == bv.size());

    auto const old_size = bv.size();
    bv.normalize();

    auto [front2, back2] = bv.contiguous_partition();
    assert(bv.size() == old_size);
    assert(front2.size() == bv.size());
    assert(back2.empty());
    assert(std::ranges::equal(
        iota | std::views::transform([](auto val) { return MoveOnly(val); }),
        front2));
    return true;
}

constexpr bool test_nontrivial_unbalanced_normalize(int size) noexcept {
    auto iota = std::views::iota(0, size);

    {
        bv::bidirectional_vector<MoveOnly> bv(iota.begin(), iota.end());
        bv.erase(bv.rbegin(), bv.rbegin() + size / 4);
        assert(size - size / 4 == bv.size());
        auto const old_size = bv.size();
        bv.normalize();
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        assert(std::ranges::equal(std::views::iota(0, size - size / 4) |
                std::views::transform([](auto val) { return MoveOnly(val); }),
            front2));
    }

    {
        bv::bidirectional_vector<MoveOnly> bv(iota.begin(), iota.end());
        bv.erase(bv.begin(), bv.begin() + size / 4);
        auto const old_size = bv.size();
        bv.normalize();
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        assert(std::ranges::equal(std::ranges::subrange(iota).next(size / 4) |
                std::views::transform([](auto val) { return MoveOnly(val); }),
            front2));
    }

    {
        bv::bidirectional_vector<MoveOnly> bv(iota.begin(), iota.end());
        {
            auto const [front, back] = bv.contiguous_partition();
            if (front.size() < back.size()) {
                bv.erase(bv.end() - (back.size() - front.size()), bv.end());
            } else if (front.size() > back.size()) {
                bv.erase(bv.rend() - (front.size() - back.size()), bv.rend());
            }
        }

        {
            auto const [front, back] = bv.contiguous_partition();
            assert(front.size() == back.size());
        }

        auto const old_size = bv.size();
        bv.normalize();
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        assert(std::ranges::equal(
            std::views::iota(front2.front().get(), front2.back().get() + 1) |
                std::views::transform([](auto val) { return MoveOnly(val); }),
            front2));
    }

    return true;
}

class LifetimeCounter {
public:
    static inline constinit int count = 0;
    LifetimeCounter(std::integral auto) noexcept { ++count; }
    LifetimeCounter(LifetimeCounter const&) noexcept { ++count; }
    LifetimeCounter(LifetimeCounter&&) noexcept { ++count; }
    LifetimeCounter& operator=(LifetimeCounter const&) noexcept {
        return *this;
    }
    LifetimeCounter& operator=(LifetimeCounter&&) noexcept { return *this; }
    ~LifetimeCounter() { --count; }
};

bool verify_object_lifetime(int size) noexcept {
    auto iota = std::views::iota(0, size);

    assert(LifetimeCounter::count == 0);
    {
        bv::bidirectional_vector<LifetimeCounter> bv(iota.begin(), iota.end());
        assert(LifetimeCounter::count == bv.size());
        bv.erase(bv.rbegin(), bv.rbegin() + size / 4);
        assert(LifetimeCounter::count == bv.size());
        assert(size - size / 4 == bv.size());
        auto const old_size = bv.size();
        bv.normalize();
        assert(LifetimeCounter::count == bv.size());
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        bv.append_range(std::views::iota(0u, bv.capacity() - bv.size()));
        assert(LifetimeCounter::count == bv.size());
        assert(bv.size() == bv.capacity());
    }
    assert(LifetimeCounter::count == 0);
    {
        bv::bidirectional_vector<LifetimeCounter> bv(iota.begin(), iota.end());
        assert(LifetimeCounter::count == bv.size());
        bv.erase(bv.begin(), bv.begin() + size / 4);
        assert(LifetimeCounter::count == bv.size());
        auto const old_size = bv.size();
        bv.normalize();
        assert(LifetimeCounter::count == bv.size());
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        bv.append_range(std::views::iota(0u, bv.capacity() - bv.size()));
        assert(LifetimeCounter::count == bv.size());
        assert(bv.size() == bv.capacity());
    }
    assert(LifetimeCounter::count == 0);

    {
        bv::bidirectional_vector<LifetimeCounter> bv(iota.begin(), iota.end());
        assert(LifetimeCounter::count == bv.size());
        {
            auto const [front, back] = bv.contiguous_partition();
            if (front.size() < back.size()) {
                bv.erase(bv.end() - (back.size() - front.size()), bv.end());
            } else if (front.size() > back.size()) {
                bv.erase(bv.rend() - (front.size() - back.size()), bv.rend());
            }
            assert(LifetimeCounter::count == bv.size());
        }

        {
            auto const [front, back] = bv.contiguous_partition();
            assert(front.size() == back.size());
            assert(LifetimeCounter::count == bv.size());
        }

        auto const old_size = bv.size();
        bv.normalize();
        assert(LifetimeCounter::count == bv.size());
        auto [front2, back2] = bv.contiguous_partition();
        assert(bv.size() == old_size);
        assert(front2.size() == bv.size());
        assert(back2.empty());
        bv.append_range(std::views::iota(0u, bv.capacity() - bv.size()));
        assert(LifetimeCounter::count == bv.size());
        assert(bv.size() == bv.capacity());
    }

    assert(LifetimeCounter::count == 0);
    return true;
}

static bool gCopyConstructorShouldThrow = false;
static bool gMoveConstructorShouldThrow = false;

class CMyClass {
public:
    CMyClass(int tag) : fMagicValue(kStartedConstructionMagicValue), fTag(tag) {
        // Signal that the constructor has finished running
        fMagicValue = kFinishedConstructionMagicValue;
    }

public:
    CMyClass(CMyClass const& iOther)
        : fMagicValue(kStartedConstructionMagicValue)
        , fTag(iOther.fTag) {
        // If requested, throw an exception _before_ setting fMagicValue to
        // kFinishedConstructionMagicValue
        if (gCopyConstructorShouldThrow) {
            throw std::exception();
        }
        // Signal that the constructor has finished running
        fMagicValue = kFinishedConstructionMagicValue;
    }

    CMyClass(CMyClass&& iOther)
        : fMagicValue(kStartedConstructionMagicValue)
        , fTag(iOther.fTag) {
        // If requested, throw an exception _before_ setting fMagicValue to
        // kFinishedConstructionMagicValue
        if (gMoveConstructorShouldThrow) {
            throw std::exception();
        }
        // Signal that the constructor has finished running
        fMagicValue = kFinishedConstructionMagicValue;
    }

    CMyClass& operator=(CMyClass const& other) {
        fMagicValue = other.fMagicValue;
        fTag = other.fTag;
        return *this;
    }

    CMyClass& operator=(CMyClass&& other) {
        fMagicValue = other.fMagicValue;
        fTag = other.fTag;
        return *this;
    }

public:
    ~CMyClass() {
        // Only instances for which the constructor has finished running should
        // be destructed
        assert(fMagicValue == kFinishedConstructionMagicValue);
    }

    bool equal(CMyClass const& rhs) const {
        return fTag == rhs.fTag && fMagicValue == rhs.fMagicValue;
    }

private:
    int fMagicValue;
    int fTag;

private:
    static inline int kStartedConstructionMagicValue = 0;

private:
    static inline int kFinishedConstructionMagicValue = 12345;
};

bool test_exception_safety() {
    bv::bidirectional_vector<CMyClass> bv;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> sizes(16, 64);
    std::uniform_int_distribution<int> args(-128, 128);
    for (auto i : std::views::iota(static_cast<size_t>(0), sizes(gen))) {
        bv.emplace_back(args(gen));
    }

    auto [front, back] = bv.contiguous_partition();
    assert(front.size() != bv.size());
    assert(front.size() + back.size() == bv.size());

    static_assert(!noexcept(bv.normalize()));
    gMoveConstructorShouldThrow = true;
    try {
        bv.normalize();
        assert(false);
    } catch (...) {
        auto [front2, back2] = bv.contiguous_partition();
        assert(front2.size() != bv.size());
        assert(front2.size() + back2.size() == bv.size());
        assert(front2.data() == front.data());
        assert(front2.size() == front.size());
        assert(back2.data() == back.data());
        assert(back2.size() == back.size());
    }

    return true;
}

int main() {
    static_assert(test_empty());
    static_assert(test_trivial_precontiguous());
    static_assert(test_trivial_normalize(12));
    static_assert(test_trivial_normalize(36));
    static_assert(test_trivial_normalize(64));
    static_assert(test_trivial_unbalanced_normalize(37));
    static_assert(test_trivial_unbalanced_normalize(76));
    static_assert(test_nontrivial_precontiguous());
    static_assert(test_nontrivial_normalize(12));
    static_assert(test_nontrivial_normalize(36));
    static_assert(test_nontrivial_normalize(64));
    static_assert(test_nontrivial_unbalanced_normalize(37));
    static_assert(test_nontrivial_unbalanced_normalize(76));

    assert(test_empty());
    assert(test_trivial_precontiguous());
    assert(test_trivial_normalize(12));
    assert(test_trivial_normalize(36));
    assert(test_trivial_normalize(64));
    assert(test_trivial_unbalanced_normalize(37));
    assert(test_trivial_unbalanced_normalize(76));
    assert(test_nontrivial_precontiguous());
    assert(test_nontrivial_normalize(12));
    assert(test_nontrivial_normalize(36));
    assert(test_nontrivial_normalize(64));
    assert(test_nontrivial_unbalanced_normalize(37));
    assert(test_nontrivial_unbalanced_normalize(76));
    assert(verify_object_lifetime(59));
    assert(test_exception_safety());
    return 0;
}
