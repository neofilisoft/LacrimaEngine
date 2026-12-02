#include "TestFramework.h"

#include "core/handle/Handle.h"

using namespace lacrima;

namespace
{
    struct DummyObject
    {
        int value = 0;
    };
}

DT_TEST(SlotMap_CreateGetDestroy)
{
    SlotMap<DummyObject> slots;

    Handle<DummyObject> h1 = slots.Create();
    slots.Get(h1)->value = 42;

    DT_EXPECT_TRUE(slots.IsValid(h1));
    DT_EXPECT_EQ(slots.Get(h1)->value, 42);
    DT_EXPECT_EQ(slots.LiveCount(), static_cast<usize>(1));

    slots.Destroy(h1);
    DT_EXPECT_TRUE(!slots.IsValid(h1));
    DT_EXPECT_TRUE(slots.Get(h1) == nullptr);
    DT_EXPECT_EQ(slots.LiveCount(), static_cast<usize>(0));
}

DT_TEST(SlotMap_StaleHandleDetectedAfterSlotReuse)
{
    SlotMap<DummyObject> slots;

    Handle<DummyObject> h1 = slots.Create();
    slots.Destroy(h1);

    // New Create() should reuse h1's freed slot index but bump the
    // generation, so h1 (captured before the destroy) must now be detected
    // as stale even though its raw index matches the new object's slot.
    Handle<DummyObject> h2 = slots.Create();

    DT_EXPECT_EQ(h1.index, h2.index);
    DT_EXPECT_TRUE(h1.generation != h2.generation);
    DT_EXPECT_TRUE(!slots.IsValid(h1));
    DT_EXPECT_TRUE(slots.IsValid(h2));
}

DT_TEST(SlotMap_NullHandleIsInvalid)
{
    SlotMap<DummyObject> slots;
    Handle<DummyObject> nullHandle;

    DT_EXPECT_TRUE(nullHandle.IsNull());
    DT_EXPECT_TRUE(!slots.IsValid(nullHandle));
}

DT_TEST(SlotMap_ForEachValidSkipsFreedSlots)
{
    SlotMap<DummyObject> slots;

    Handle<DummyObject> h1 = slots.Create();
    Handle<DummyObject> h2 = slots.Create();
    Handle<DummyObject> h3 = slots.Create();

    slots.Get(h1)->value = 1;
    slots.Get(h2)->value = 2;
    slots.Get(h3)->value = 3;

    slots.Destroy(h2);

    int sum = 0;
    int count = 0;
    slots.ForEachValid([&](Handle<DummyObject>, DummyObject& obj) {
        sum += obj.value;
        ++count;
    });

    DT_EXPECT_EQ(count, 2);
    DT_EXPECT_EQ(sum, 4); // 1 + 3, h2 (value 2) should be skipped.
}

DT_TEST(Handle_EqualityAndHashing)
{
    Handle<DummyObject> a(5, 2);
    Handle<DummyObject> b(5, 2);
    Handle<DummyObject> c(5, 3);

    DT_EXPECT_TRUE(a == b);
    DT_EXPECT_TRUE(a != c);

    Handle<DummyObject>::Hasher hasher;
    DT_EXPECT_EQ(hasher(a), hasher(b));
}

