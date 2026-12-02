#include "core/platform/Types.h"
#include "TestFramework.h"
#include "simulation/world/SimulationWorld.h"
#include "simulation/navigation/NavAgentComponent.h"
#include "simulation/spatial/TransformComponent.h"
#include "core/math/Math.h"

#include "core/jobs/JobSystem.h"

using namespace lacrima;
using namespace lacrima::sim;

namespace
{
    struct ScopedJobSystem
    {
        ScopedJobSystem() { lacrima::JobSystem::Get().Initialize(2); }
        ~ScopedJobSystem() { lacrima::JobSystem::Get().Shutdown(); }
    };
}

DT_TEST(Navigation_InitializeAndStep)
{
    ScopedJobSystem jobs;
    SimulationWorld world(2);
    
    // Grab the first entity to test navigation
    Entity e1;
    world.Transforms().ForEach([&](Entity e, TransformComponent&) {
        if (e1.index == 0) e1 = e; // Get first one
    });

    NavAgentComponent* agent = world.NavAgents().Get(e1);
    TransformComponent* transform = world.Transforms().Get(e1);
    
    DT_EXPECT_TRUE(agent != nullptr);
    DT_EXPECT_TRUE(transform != nullptr);

    transform->x = 0.0f;
    transform->y = 0.0f;
    transform->z = 0.0f;

    // Test a basic path request
    std::vector<Vec3> path = world.GetNavigationSystem().FindPath(
        Vec3(0.0f, 0.0f, 0.0f),
        Vec3(10.0f, 0.0f, 10.0f)
    );

    // With our simple 100x100 test nav mesh around the origin, it should succeed
    // and yield a path.
    DT_EXPECT_TRUE(path.size() >= 2); 

    // Assign the path
    agent->SetPath(path);
    DT_EXPECT_TRUE(agent->hasPath);
    DT_EXPECT_TRUE(agent->currentWaypointIndex == 0);

    // Step navigation
    SimSnapshot dummySnapshot;
    world.Tick(1, 0.1, dummySnapshot);

    // Agent should have moved from origin
    DT_EXPECT_TRUE(transform->x != 0.0f || transform->z != 0.0f);
}

