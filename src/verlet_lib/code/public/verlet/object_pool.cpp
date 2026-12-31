#include "object_pool.hpp"

#include "klvk/error_handling.hpp"

namespace verlet
{
std::tuple<ObjectId, VerletObject&> ObjectPool::Alloc()
{
    if (first_free_ != kInvalidObjectIndex)
    {
        const auto index = first_free_;
        auto& object = entries_[index];
        first_free_ = object.next_;
        object = VerletObject{};
        ++count_;
        return {ObjectId::FromValue(index), object};
    }

    klvk::ErrorHandling::Ensure(entries_.size() < kInvalidObjectIndex, "Particle index limit reached");
    const auto id = ObjectId::FromValue(entries_.size());
    auto& object = entries_.emplace_back();
    ++count_;
    return {id, object};
}

void ObjectPool::Free(ObjectId id)
{
    klvk::ErrorHandling::Ensure(Contains(id), "Cannot free missing object {}", id.GetValue());
    auto& object = entries_[id.GetValue()];
    object.live_ = false;
    object.next_ = first_free_;
    first_free_ = static_cast<uint32_t>(id.GetValue());
    --count_;
}

void ObjectPool::Clear()
{
    entries_.clear();
    first_free_ = kInvalidObjectIndex;
    count_ = 0;
}
}  // namespace verlet
