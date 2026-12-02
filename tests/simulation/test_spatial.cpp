#include "TestFramework.h"
#include "simulation/spatial/SpatialSystem.h"
#include "simulation/spatial/TransformComponent.h"
#include "simulation/spatial/InteractableComponent.h"
#include "simulation/spatial/SpatialHashGrid.h"
#include "runtime/EntityAllocator.h"

namespace
{
    using namespace lacrima;
    using namespace lacrima::sim;
}

DT_TEST(SpatialSystem_DistanceSq)
{
    TransformComponent a;
    a.x = 0.0f;
    a.y = 0.0f;
    a.z = 0.0f;

    TransformComponent b;
    b.x = 3.0f;
    b.y = 0.0f;
    b.z = 4.0f;

    f32 distSq = SpatialSystem::DistanceSq(a, b);
    DT_EXPECT_NEAR(distSq, 25.0f, 0.0001f); // 3^2 + 4^2 = 9 + 16 = 25
}

DT_TEST(SpatialSystem_FindInteractablesInRange)
{
    EntityAllocator entities;
    ComponentArray<Entity, TransformComponent> transforms;
    ComponentArray<Entity, InteractableComponent> interactables;

    transforms.Reserve(10);
    interactables.Reserve(10);

    // Entity 0: The seeker
    Entity seeker = entities.Create();
    TransformComponent seekerTx;
    seekerTx.x = 0.0f;
    seekerTx.z = 0.0f;
    transforms.Add(seeker, seekerTx);

    // Entity 1: Close interactable
    Entity closeObj = entities.Create();
    TransformComponent closeTx;
    closeTx.x = 5.0f;
    closeTx.z = 0.0f;
    transforms.Add(closeObj, closeTx);
    InteractableComponent closeInt;
    interactables.Add(closeObj, closeInt);

    // Entity 2: Far interactable
    Entity farObj = entities.Create();
    TransformComponent farTx;
    farTx.x = 20.0f;
    farTx.z = 0.0f;
    transforms.Add(farObj, farTx);
    InteractableComponent farInt;
    interactables.Add(farObj, farInt);

    // Entity 3: Close but NOT interactable
    Entity notObj = entities.Create();
    TransformComponent notTx;
    notTx.x = 2.0f;
    notTx.z = 0.0f;
    transforms.Add(notObj, notTx);

    // Find within radius 10
    std::vector<Entity> found = SpatialSystem::FindInteractablesInRange(seekerTx, 10.0f, transforms, interactables);

    // Should only find the close interactable
    DT_EXPECT_EQ(found.size(), static_cast<usize>(1));
    if (!found.empty())
    {
        DT_EXPECT_EQ(found[0].index, closeObj.index);
    }
}

DT_TEST(SpatialSystem_GridQueryReturnsOnlyNearby)
{
    EntityAllocator entities;
    ComponentArray<Entity, TransformComponent> transforms;
    ComponentArray<Entity, InteractableComponent> interactables;

    transforms.Reserve(10);
    interactables.Reserve(10);

    // Entity 0: The seeker
    Entity seeker = entities.Create();
    TransformComponent seekerTx;
    seekerTx.x = 0.0f;
    seekerTx.z = 0.0f;
    transforms.Add(seeker, seekerTx);

    // Entity 1: Close interactable
    Entity closeObj = entities.Create();
    TransformComponent closeTx;
    closeTx.x = 5.0f;
    closeTx.z = 0.0f;
    transforms.Add(closeObj, closeTx);
    InteractableComponent closeInt;
    interactables.Add(closeObj, closeInt);

    // Entity 2: Far interactable
    Entity farObj = entities.Create();
    TransformComponent farTx;
    farTx.x = 20.0f;
    farTx.z = 0.0f;
    transforms.Add(farObj, farTx);
    InteractableComponent farInt;
    interactables.Add(farObj, farInt);

    // Entity 3: Close but NOT interactable
    Entity notObj = entities.Create();
    TransformComponent notTx;
    notTx.x = 2.0f;
    notTx.z = 0.0f;
    transforms.Add(notObj, notTx);

    SpatialHashGrid grid(10.0f);
    grid.Build(transforms, interactables);

    std::vector<Entity> found = grid.FindInRange(seekerTx, 10.0f, transforms);

    // Should only find the close interactable
    DT_EXPECT_EQ(found.size(), static_cast<usize>(1));
    if (!found.empty())
    {
        DT_EXPECT_EQ(found[0].index, closeObj.index);
    }
}

