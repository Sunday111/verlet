#include "verlet/object_pool.hpp"

#include <vector>

#include "gtest/gtest.h"

namespace
{
std::vector<verlet::ObjectId> Identifiers(const verlet::ObjectPool& pool)
{
    std::vector<verlet::ObjectId> ids;
    for (const verlet::ObjectId id : pool.Identifiers()) ids.push_back(id);
    return ids;
}
}  // namespace

TEST(ObjectPoolTest, StartsEmpty)  // NOLINT
{
    const verlet::ObjectPool pool;
    EXPECT_EQ(pool.ObjectsCount(), 0U);
    EXPECT_TRUE(Identifiers(pool).empty());
}

TEST(ObjectPoolTest, AllocReportsTheObject)  // NOLINT
{
    verlet::ObjectPool pool;
    const auto [id, object] = pool.Alloc();

    EXPECT_EQ(pool.ObjectsCount(), 1U);
    EXPECT_EQ(Identifiers(pool), std::vector{id});
}

TEST(ObjectPoolTest, AllocatedObjectsAreDistinct)  // NOLINT
{
    verlet::ObjectPool pool;
    const auto [a, object_a] = pool.Alloc();
    const auto [b, object_b] = pool.Alloc();

    EXPECT_NE(a, b);
    EXPECT_EQ(pool.ObjectsCount(), 2U);
    EXPECT_EQ(Identifiers(pool).size(), 2U);
}

// Writing through the reference Alloc returned has to be visible through the pool.
TEST(ObjectPoolTest, KeepsWhatWasWrittenThroughTheReference)  // NOLINT
{
    verlet::ObjectPool pool;
    const auto [id, object] = pool.Alloc();
    object.position = {3.f, 4.f};
    object.movable = true;

    const verlet::VerletObject& stored = pool.Get(id);
    EXPECT_EQ(stored.position.x(), 3.f);
    EXPECT_EQ(stored.position.y(), 4.f);
    EXPECT_TRUE(stored.IsMovable());
}

TEST(ObjectPoolTest, FreeDropsTheObject)  // NOLINT
{
    verlet::ObjectPool pool;
    const auto [kept, kept_object] = pool.Alloc();
    const auto [dropped, dropped_object] = pool.Alloc();

    pool.Free(dropped);

    EXPECT_EQ(pool.ObjectsCount(), 1U);
    EXPECT_EQ(Identifiers(pool), std::vector{kept});
}

// A freed slot goes on the free list, so the next allocation takes it back rather than
// growing the pool.
TEST(ObjectPoolTest, ReusesAFreedSlot)  // NOLINT
{
    verlet::ObjectPool pool;
    const auto [first, first_object] = pool.Alloc();
    pool.Free(first);

    const auto [second, second_object] = pool.Alloc();

    EXPECT_EQ(second, first);
    EXPECT_EQ(pool.ObjectsCount(), 1U);
}

TEST(ObjectPoolTest, ClearRemovesEverything)  // NOLINT
{
    verlet::ObjectPool pool;
    for (size_t i = 0; i != 8; ++i)
    {
        [[maybe_unused]] const auto entry = pool.Alloc();
    }

    pool.Clear();

    EXPECT_EQ(pool.ObjectsCount(), 0U);
    EXPECT_TRUE(Identifiers(pool).empty());
}

// A simulation replayed from the start has to see the identifiers it saw the
// first time, in the same order, because the order objects are stored in decides
// the order they are solved in.
TEST(ObjectPoolTest, ClearedPoolAllocatesLikeANewOne)  // NOLINT
{
    verlet::ObjectPool pool;
    std::vector<verlet::ObjectId> before;
    for (size_t i = 0; i != 8; ++i) before.push_back(std::get<0>(pool.Alloc()));

    pool.Clear();

    std::vector<verlet::ObjectId> after;
    for (size_t i = 0; i != 8; ++i) after.push_back(std::get<0>(pool.Alloc()));

    EXPECT_EQ(after, before);
    EXPECT_EQ(Identifiers(pool), before);
}

// Clearing a pool with holes in it must not trip over the free slots.
TEST(ObjectPoolTest, ClearsAPoolWithHoles)  // NOLINT
{
    verlet::ObjectPool pool;
    std::vector<verlet::ObjectId> ids;
    for (size_t i = 0; i != 6; ++i) ids.push_back(std::get<0>(pool.Alloc()));

    pool.Free(ids[1]);
    pool.Free(ids[4]);
    ASSERT_EQ(pool.ObjectsCount(), 4U);

    pool.Clear();
    EXPECT_EQ(pool.ObjectsCount(), 0U);
    EXPECT_TRUE(Identifiers(pool).empty());
}

TEST(ObjectPoolTest, ContainsChecksLiveSlotsAndBounds)  // NOLINT
{
    verlet::ObjectPool pool;
    EXPECT_FALSE(pool.Contains(verlet::kInvalidObjectId));
    EXPECT_FALSE(pool.Contains(verlet::ObjectId::FromValue(0)));
    const auto id = std::get<0>(pool.Alloc());
    EXPECT_TRUE(pool.Contains(id));
    EXPECT_FALSE(pool.Contains(verlet::ObjectId::FromValue(1)));
    pool.Free(id);
    EXPECT_FALSE(pool.Contains(id));
    const auto reused = std::get<0>(pool.Alloc());
    EXPECT_EQ(id, reused);
    EXPECT_TRUE(pool.Contains(reused));
    pool.Clear();
    EXPECT_FALSE(pool.Contains(reused));
}

TEST(ObjectPoolTest, GrowthPreservesHolesAndReuseResetsEveryField)
{
    static_assert(sizeof(verlet::VerletObject) <= 28);
    verlet::ObjectPool pool;
    std::vector<verlet::ObjectId> ids;
    for (size_t index = 0; index < 4096; ++index)
    {
        auto [id, object] = pool.Alloc();
        ids.push_back(id);
        object.position = {static_cast<float>(index), 1.f};
        object.old_position = object.position;
        object.movable = true;
        object.color = {1, 2, 3, 255};
    }
    for (size_t index = 1; index < ids.size(); index += 2) pool.Free(ids[index]);
    for (size_t index = 0; index < ids.size(); index += 2)
    {
        const auto& object = pool.Get(ids[index]);
        EXPECT_EQ(object.position.x(), static_cast<float>(index));
        EXPECT_EQ(object.old_position, object.position);
        EXPECT_TRUE(object.movable);
        EXPECT_EQ(object.color.w(), 255U);
    }
    for (size_t index = ids.size(); index != 0; index -= 2)
    {
        auto [id, object] = pool.Alloc();
        EXPECT_EQ(id, ids[index - 1]);
        EXPECT_EQ(object.position, edt::Vec2f{});
        EXPECT_EQ(object.old_position, edt::Vec2f{});
        EXPECT_FALSE(object.movable);
        EXPECT_EQ(object.color, edt::Vec4<uint8_t>{});
    }
    EXPECT_EQ(Identifiers(pool), ids);
    EXPECT_EQ(pool.SlotsCount(), ids.size());
}

TEST(ObjectPoolTest, RejectsInvalidAndRepeatedFreeWithoutCorruptingReuse)
{
    verlet::ObjectPool pool;
    const auto id = std::get<0>(pool.Alloc());
    pool.Free(id);
    EXPECT_ANY_THROW(pool.Free(id));
    EXPECT_ANY_THROW(pool.Free(verlet::kInvalidObjectId));
    EXPECT_ANY_THROW(pool.Free(verlet::ObjectId::FromValue(1)));
    EXPECT_EQ(pool.ObjectsCount(), 0U);
    EXPECT_EQ(std::get<0>(pool.Alloc()), id);
    EXPECT_NE(std::get<0>(pool.Alloc()), id);
    EXPECT_EQ(pool.ObjectsCount(), 2U);
}
