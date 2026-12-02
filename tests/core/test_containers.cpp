#include "TestFramework.h"

#include "core/containers/ComponentArray.h"
#include "core/handle/Handle.h"

using namespace lacrima;

namespace
{
    struct FakeEntityTag {};
    using FakeEntity = Handle<FakeEntityTag>;

    struct NeedsData
    {
        f32 hunger = 100.0f;
    };
}

DT_TEST(ComponentArray_AddGetHasRemove)
{
    ComponentArray<FakeEntity, NeedsData> array;
    FakeEntity e1(0, 0);
    FakeEntity e2(1, 0);

    array.Add(e1).hunger = 50.0f;
    array.Add(e2).hunger = 75.0f;

    DT_EXPECT_TRUE(array.Has(e1));
    DT_EXPECT_TRUE(array.Has(e2));
    DT_EXPECT_NEAR(array.Get(e1)->hunger, 50.0f, 0.0001f);
    DT_EXPECT_NEAR(array.Get(e2)->hunger, 75.0f, 0.0001f);
    DT_EXPECT_EQ(array.Size(), static_cast<usize>(2));

    array.Remove(e1);
    DT_EXPECT_TRUE(!array.Has(e1));
    DT_EXPECT_TRUE(array.Has(e2));
    DT_EXPECT_EQ(array.Size(), static_cast<usize>(1));
}

DT_TEST(ComponentArray_SwapAndPopKeepsDenseContiguous)
{
    ComponentArray<FakeEntity, NeedsData> array;
    FakeEntity e1(0, 0);
    FakeEntity e2(1, 0);
    FakeEntity e3(2, 0);

    array.Add(e1).hunger = 1.0f;
    array.Add(e2).hunger = 2.0f;
    array.Add(e3).hunger = 3.0f;

    // Remove the middle element; e3 (last) should get swapped into e2's
    // former dense slot, and the sparse map must be updated to reflect
    // e3's new dense index so Get(e3) still resolves correctly afterward.
    array.Remove(e2);

    DT_EXPECT_EQ(array.Size(), static_cast<usize>(2));
    DT_EXPECT_TRUE(array.Has(e1));
    DT_EXPECT_TRUE(!array.Has(e2));
    DT_EXPECT_TRUE(array.Has(e3));
    DT_EXPECT_NEAR(array.Get(e3)->hunger, 3.0f, 0.0001f);

    // Verify dense array is genuinely contiguous with no holes: summing
    // via Data()/Size() direct iteration should see exactly 2 elements
    // whose values are 1.0 and 3.0, not a hole at either index.
    f32 sum = 0.0f;
    for (usize i = 0; i < array.Size(); ++i)
    {
        sum += array.Data()[i].hunger;
    }
    DT_EXPECT_NEAR(sum, 4.0f, 0.0001f);
}

DT_TEST(ComponentArray_ForEachVisitsAllLiveComponents)
{
    ComponentArray<FakeEntity, NeedsData> array;
    for (u32 i = 0; i < 10; ++i)
    {
        array.Add(FakeEntity(i, 0)).hunger = static_cast<f32>(i);
    }

    array.Remove(FakeEntity(3, 0));
    array.Remove(FakeEntity(7, 0));

    int visitCount = 0;
    f32 sum = 0.0f;
    array.ForEach([&](FakeEntity, NeedsData& data) {
        ++visitCount;
        sum += data.hunger;
    });

    DT_EXPECT_EQ(visitCount, 8);
    DT_EXPECT_NEAR(sum, 45.0f - 3.0f - 7.0f, 0.0001f); // sum(0..9) minus removed 3 and 7
}

