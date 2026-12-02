#include "TestFramework.h"
#include "simulation/world/SimulationWorld.h"
#include "simulation/spatial/LODComponent.h"
#include "simulation/animation/VisualComponent.h"
#include "simulation/spatial/TransformComponent.h"
#include "runtime/Entity.h"

#include "core/jobs/JobSystem.h"

using namespace lacrima::sim;

namespace
{
    struct ScopedJobSystem
    {
        ScopedJobSystem() { lacrima::JobSystem::Get().Initialize(2); }
        ~ScopedJobSystem() { lacrima::JobSystem::Get().Shutdown(); }
    };
}

DT_TEST(LODSystem_DistanceUpdatesLOD)
{
    ScopedJobSystem jobs;
    SimulationWorld world(1);
    lacrima::Entity e = world.CreateEntity();

    TransformComponent tr;
    tr.x = 0.0f; tr.y = 0.0f; tr.z = 20.0f;
    world.Transforms().Add(e, tr);

    LODComponent lod;
    lod.distances = { 15.0f, 30.0f, 60.0f };
    lod.assetPaths = { lacrima::StringID("high.glb"), lacrima::StringID("med.glb"), lacrima::StringID("low.glb"), lacrima::StringID("imposter.png") };
    world.LODs().Add(e, lod);

    VisualComponent vis;
    vis.assetPath = lacrima::StringID("high.glb");
    world.Visuals().Add(e, vis);

    lacrima::SimSnapshot snap;
    world.Tick(0, 0.016, snap);

    LODComponent* updatedLod = world.LODs().Get(e);
    DT_EXPECT_TRUE(updatedLod != nullptr);
    DT_EXPECT_TRUE(updatedLod->currentLOD == 1);

    VisualComponent* updatedVis = world.Visuals().Get(e);
    DT_EXPECT_TRUE(updatedVis != nullptr);
    DT_EXPECT_TRUE(updatedVis->assetPath == lacrima::StringID("med.glb"));

    TransformComponent* updatedTr = world.Transforms().Get(e);
    updatedTr->z = 70.0f;
    world.Tick(1, 0.016, snap);
    DT_EXPECT_TRUE(updatedLod->currentLOD == 3);
    DT_EXPECT_TRUE(updatedVis->assetPath == lacrima::StringID("imposter.png"));
}

