// Copyright Neofilisoft. All Rights Reserved.
#include "TestFramework.h"
#include "simulation/world/SimulationWorld.h"
#include "simulation/world/WorldStreamer.h"
#include "core/math/Frustum.h"
#include "core/jobs/JobSystem.h"

using namespace lacrima;
using namespace lacrima::sim;

namespace
{
    struct ScopedJobSystem
    {
        ScopedJobSystem() { JobSystem::Get().Initialize(2); }
        ~ScopedJobSystem() { JobSystem::Get().Shutdown(); }
    };
}

DT_TEST(WorldStreamer_ChunkCoordCalculation)
{
    WorldStreamer streamer;
    streamer.Init(64.0f, 128.0f);

    ChunkPos p0 = streamer.GetChunkPos(0.0f, 0.0f);
    DT_EXPECT_EQ(p0.x, 0);
    DT_EXPECT_EQ(p0.z, 0);

    ChunkPos p1 = streamer.GetChunkPos(63.9f, 63.9f);
    DT_EXPECT_EQ(p1.x, 0);
    DT_EXPECT_EQ(p1.z, 0);

    ChunkPos p2 = streamer.GetChunkPos(64.0f, 64.0f);
    DT_EXPECT_EQ(p2.x, 1);
    DT_EXPECT_EQ(p2.z, 1);

    ChunkPos pNeg = streamer.GetChunkPos(-1.0f, -65.0f);
    DT_EXPECT_EQ(pNeg.x, -1);
    DT_EXPECT_EQ(pNeg.z, -2);

    AABB bounds = streamer.GetChunkBounds(ChunkPos{ 2, -3 }, -50.0f, 200.0f);
    DT_EXPECT_NEAR(bounds.min.x, 128.0f, 0.001f);
    DT_EXPECT_NEAR(bounds.max.x, 192.0f, 0.001f);
    DT_EXPECT_NEAR(bounds.min.y, -50.0f, 0.001f);
    DT_EXPECT_NEAR(bounds.max.y, 200.0f, 0.001f);
    DT_EXPECT_NEAR(bounds.min.z, -192.0f, 0.001f);
    DT_EXPECT_NEAR(bounds.max.z, -128.0f, 0.001f);
}

DT_TEST(Frustum_AABBIntersection)
{
    // Camera at (0, 2, 5) looking toward origin (0, 0, 0)
    Mat4 view = Mat4::LookAt(Vec3(0.0f, 2.0f, 5.0f), Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f));
    Mat4 proj = Mat4::Perspective(60.0f * (3.14159265f / 180.0f), 16.0f / 9.0f, 0.1f, 100.0f);
    Mat4 vp = proj * view;

    Frustum frustum = Frustum::FromViewProjection(vp);

    // Box at the origin (directly in front of camera)
    AABB centerBox(Vec3(-1.0f, -1.0f, -1.0f), Vec3(1.0f, 1.0f, 1.0f));
    DT_EXPECT_TRUE(frustum.Intersects(centerBox));

    // Box far behind the camera at +Z
    AABB behindBox(Vec3(-1.0f, 0.0f, 20.0f), Vec3(1.0f, 2.0f, 25.0f));
    DT_EXPECT_TRUE(!(frustum.Intersects(behindBox)));

    // Box far off to the right (+X)
    AABB rightBox(Vec3(150.0f, -1.0f, -1.0f), Vec3(160.0f, 1.0f, 1.0f));
    DT_EXPECT_TRUE(!(frustum.Intersects(rightBox)));

    // Box far beyond the far plane (z < -150)
    AABB farBox(Vec3(-1.0f, -1.0f, -200.0f), Vec3(1.0f, 1.0f, -190.0f));
    DT_EXPECT_TRUE(!(frustum.Intersects(farBox)));
}

DT_TEST(WorldStreamer_StreamingLoadsAndUnloadsWithJobSystem)
{
    ScopedJobSystem jobs;
    SimulationWorld world(1);

    WorldStreamer& streamer = world.Streamer();
    streamer.Init(64.0f, 80.0f); // Radius 80m covers center chunk and adjacent 4-8 chunks
    streamer.SetViewerPosition(Vec3(0.0f, 0.0f, 0.0f));

    // First tick triggers loading jobs
    SimSnapshot snap;
    world.Tick(0, 0.016, snap);

    // Wait for async background jobs to complete
    streamer.WaitAllPendingJobs();

    // Second tick processes completed jobs on main thread
    world.Tick(1, 0.016, snap);

    DT_EXPECT_TRUE(streamer.IsChunkLoaded(ChunkPos{ 0, 0 }));
    usize loadedCount = streamer.GetLoadedChunkCount();
    DT_EXPECT_TRUE(loadedCount > 0);

    // Move viewer 1000 meters away
    streamer.SetViewerPosition(Vec3(1000.0f, 0.0f, 1000.0f));

    // Tick to enqueue new chunks and check unloading
    world.Tick(2, 0.016, snap);
    streamer.WaitAllPendingJobs();
    world.Tick(3, 0.016, snap);

    ChunkPos newCenter = streamer.GetChunkPos(1000.0f, 1000.0f);
    DT_EXPECT_TRUE(streamer.IsChunkLoaded(newCenter));

    // Old chunk (0, 0) should now be completely unloaded (far beyond unload radius)
    DT_EXPECT_TRUE(!(streamer.IsChunkLoaded(ChunkPos{ 0, 0 })));
}

DT_TEST(WorldStreamer_FrustumCulling)
{
    ScopedJobSystem jobs;
    SimulationWorld world(1);

    WorldStreamer& streamer = world.Streamer();
    streamer.Init(64.0f, 150.0f);
    streamer.SetViewerPosition(Vec3(0.0f, 0.0f, 0.0f));

    SimSnapshot snap;
    world.Tick(0, 0.016, snap);
    streamer.WaitAllPendingJobs();
    world.Tick(1, 0.016, snap);

    // Camera at (0, 10, 0) looking along +X axis
    Mat4 view = Mat4::LookAt(Vec3(0.0f, 10.0f, 0.0f), Vec3(50.0f, 10.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f));
    Mat4 proj = Mat4::Perspective(60.0f * (3.14159265f / 180.0f), 1.0f, 0.1f, 200.0f);
    Frustum frustum = Frustum::FromViewProjection(proj * view);

    std::vector<ChunkPos> visibleChunks;
    streamer.GetVisibleChunks(frustum, visibleChunks);

    // Visible chunks should be non-empty and all visible chunks must have x >= 0 (looking +X)
    DT_EXPECT_TRUE(!visibleChunks.empty());
    for (const auto& pos : visibleChunks)
    {
        // Chunk bounds max.x must be >= 0 since camera is at x=0 looking +X
        AABB bounds = streamer.GetChunkBounds(pos);
        DT_EXPECT_TRUE(bounds.max.x >= -10.0f);
    }
}
