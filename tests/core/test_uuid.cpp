#include "TestFramework.h"

#include "core/uuid/UUID.h"

#include <unordered_set>

using namespace lacrima;

DT_TEST(UUID_NullIsNull)
{
    DT_EXPECT_TRUE(UUID::Null().IsNull());
}

DT_TEST(UUID_HasherWorksInUnorderedSet)
{
    std::unordered_set<UUID, UUID::Hasher> ids;

    for (int i = 0; i < 100; ++i)
    {
        ids.insert(UUID::Generate());
    }

    // Extremely unlikely to collide across 100 v4 UUIDs; if the hasher or
    // generator were broken (e.g. always returning the same value), this
    // count would be far below 100.
    DT_EXPECT_EQ(ids.size(), static_cast<usize>(100));
}

DT_TEST(UUID_MalformedStringReturnsNull)
{
    UUID parsed = UUID::FromString("not-a-valid-uuid");
    DT_EXPECT_TRUE(parsed.IsNull());
}

