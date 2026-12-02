#include "TestFramework.h"

#include "simulation/interaction/InteractionQueue.h"

using namespace lacrima;
using namespace lacrima::sim;

DT_TEST(InteractionTable_RegisterAndFind)
{
    InteractionTable table;

    InteractionDef cook;
    cook.name = lacrima::StringID("Cook");
    cook.luaCheckFunction = "Fridge_Cook_Check";
    cook.luaRunFunction = "Fridge_Cook_Run";
    table.Register(cook);

    InteractionDef eat;
    eat.name = lacrima::StringID("Eat");
    table.Register(eat);

    const InteractionDef* found = table.Find(lacrima::StringID("Cook"));
    DT_EXPECT_TRUE(found != nullptr);
    if (found)
    {
        DT_EXPECT_EQ(found->luaCheckFunction, std::string("Fridge_Cook_Check"));
    }

    DT_EXPECT_TRUE(table.Find(lacrima::StringID("NonExistent")) == nullptr);
    DT_EXPECT_EQ(table.All().size(), static_cast<usize>(2));
}

DT_TEST(InteractionQueue_FIFOOrdering)
{
    InteractionTable table;
    InteractionDef a; a.name = lacrima::StringID("A");
    InteractionDef b; b.name = lacrima::StringID("B");
    InteractionDef c; c.name = lacrima::StringID("C");
    table.Register(a);
    table.Register(b);
    table.Register(c);

    InteractionQueue queue;
    Entity dummyTarget(1, 0);

    queue.Push(*table.Find(lacrima::StringID("A")), dummyTarget);
    queue.Push(*table.Find(lacrima::StringID("B")), dummyTarget);
    queue.Push(*table.Find(lacrima::StringID("C")), dummyTarget);

    DT_EXPECT_EQ(queue.Size(), static_cast<usize>(3));

    QueuedInteraction* front = queue.Front();
    DT_EXPECT_TRUE(front != nullptr);
    if (front) DT_EXPECT_EQ(front->def->name, lacrima::StringID("A"));

    queue.PopFront();
    front = queue.Front();
    if (front) DT_EXPECT_EQ(front->def->name, lacrima::StringID("B"));

    queue.PopFront();
    front = queue.Front();
    if (front) DT_EXPECT_EQ(front->def->name, lacrima::StringID("C"));

    queue.PopFront();
    DT_EXPECT_TRUE(queue.IsEmpty());
    DT_EXPECT_TRUE(queue.Front() == nullptr);
}

DT_TEST(InteractionQueue_AutonomousFlagPreserved)
{
    InteractionTable table;
    InteractionDef sleep; sleep.name = lacrima::StringID("Sleep");
    table.Register(sleep);

    InteractionQueue queue;
    Entity target(2, 0);

    queue.PushAutonomous(*table.Find(lacrima::StringID("Sleep")), target);

    QueuedInteraction* front = queue.Front();
    DT_EXPECT_TRUE(front != nullptr);
    if (front)
    {
        DT_EXPECT_TRUE(front->isAutonomous);
    }
}

DT_TEST(InteractionQueue_PlayerPushIsNotAutonomous)
{
    InteractionTable table;
    InteractionDef sit; sit.name = lacrima::StringID("Sit");
    table.Register(sit);

    InteractionQueue queue;
    Entity target(3, 0);

    queue.Push(*table.Find(lacrima::StringID("Sit")), target);

    QueuedInteraction* front = queue.Front();
    DT_EXPECT_TRUE(front != nullptr);
    if (front)
    {
        DT_EXPECT_TRUE(!front->isAutonomous);
    }
}

DT_TEST(InteractionQueue_ClearEmptiesQueue)
{
    InteractionTable table;
    InteractionDef def; def.name = lacrima::StringID("X");
    table.Register(def);

    InteractionQueue queue;
    Entity target(4, 0);
    queue.Push(*table.Find(lacrima::StringID("X")), target);
    queue.Push(*table.Find(lacrima::StringID("X")), target);

    DT_EXPECT_EQ(queue.Size(), static_cast<usize>(2));
    queue.Clear();
    DT_EXPECT_TRUE(queue.IsEmpty());
}

