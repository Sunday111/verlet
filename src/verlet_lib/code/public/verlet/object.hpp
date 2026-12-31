#pragma once

#include <cstdint>
#include <limits>

#include "edt/math/matrix.hpp"
#include "edt/template/tagged_identifier.hpp"

namespace verlet
{
using namespace edt::lazy_matrix_aliases;  // NOLINT

struct ObjectIdTag;
using ObjectId = edt::TaggedIdentifier<ObjectIdTag, size_t>;
static constexpr auto kInvalidObjectId = ObjectId{};

static constexpr uint32_t kInvalidObjectIndex = std::numeric_limits<uint32_t>::max();

class VerletObject
{
public:
    VerletObject() = default;
    VerletObject(const VerletObject&) = delete;
    VerletObject(VerletObject&&) = default;

    Vec2f position{};
    Vec2f old_position{};

    Vec4<uint8_t> color{};
    bool movable = false;

    [[nodiscard]] bool IsMovable() const { return movable; }

    [[nodiscard]] static constexpr float GetRadius() { return 0.5f; }

private:
    friend class ObjectPool;
    friend class VerletSolver;
    VerletObject& operator=(VerletObject&&) = default;

    bool live_ = true;
    // A live slot belongs to a grid cell, a vacant one to the pool's free list.
    uint32_t next_ = kInvalidObjectIndex;
};

}  // namespace verlet
