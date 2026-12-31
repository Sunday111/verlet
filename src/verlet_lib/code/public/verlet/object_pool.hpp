#pragma once

#include <cassert>
#include <ranges>
#include <tuple>
#include <vector>

#include "object.hpp"

namespace verlet
{
class ObjectPool
{
public:
    ObjectPool() = default;
    ObjectPool(const ObjectPool&) = delete;
    ObjectPool& operator=(const ObjectPool&) = delete;

    [[nodiscard]] VerletObject& Get(ObjectId id)
    {
        assert(Contains(id));
        return entries_[id.GetValue()];
    }

    [[nodiscard]] const VerletObject& Get(ObjectId id) const
    {
        assert(Contains(id));
        return entries_[id.GetValue()];
    }

    [[nodiscard]] bool Contains(ObjectId id) const
    {
        return id.GetValue() < entries_.size() && entries_[id.GetValue()].live_;
    }

    [[nodiscard]] size_t SlotsCount() const { return entries_.size(); }

    [[nodiscard]] auto Identifiers(size_t begin, size_t end) const
    {
        return std::views::iota(begin, end) |
               std::views::filter([this](size_t index) { return entries_[index].live_; }) |
               std::views::transform([](size_t index) { return ObjectId::FromValue(index); });
    }

    [[nodiscard]] auto Identifiers() const { return Identifiers(0, SlotsCount()); }

    [[nodiscard]] auto IdentifiersAndObjects()
    {
        return Identifiers() |
               std::views::transform(
                   [this](ObjectId id) -> std::tuple<ObjectId, VerletObject&> { return {id, Get(id)}; });
    }

    [[nodiscard]] auto IdentifiersAndObjects() const
    {
        return Identifiers() |
               std::views::transform(
                   [this](ObjectId id) -> std::tuple<ObjectId, const VerletObject&> { return {id, Get(id)}; });
    }

    [[nodiscard]] auto Objects()
    {
        return Identifiers() | std::views::transform([this](ObjectId id) -> decltype(auto) { return Get(id); });
    }

    [[nodiscard]] auto Objects() const
    {
        return Identifiers() | std::views::transform([this](ObjectId id) -> decltype(auto) { return Get(id); });
    }

    std::tuple<ObjectId, VerletObject&> Alloc();
    void Free(ObjectId id);
    [[nodiscard]] size_t ObjectsCount() const { return count_; }

    void Clear();

private:
    std::vector<VerletObject> entries_;
    size_t count_ = 0;
    uint32_t first_free_ = kInvalidObjectIndex;
};
}  // namespace verlet
