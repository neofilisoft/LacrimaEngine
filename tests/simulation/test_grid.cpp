#include "TestFramework.h"
#include "simulation/grid/IsometricCoord.h"
#include "simulation/grid/LotGridComponent.h"
#include "simulation/grid/LotGridSystem.h"
#include "simulation/grid/GridPathfinder.h"
#include "simulation/sprite/IsometricDepthSorter.h"
#include "simulation/interaction/RoutingSlotComponent.h"

using namespace lacrima;
using namespace lacrima::sim;

DT_TEST(IsometricCoord_RoundTrip)
{
    const f32 tw = 64.0f;
    const f32 th = 32.0f;
    const Vec2 origin{ 100.0f, 200.0f };

    const TilePos testCases[] = {
        { 0, 0 },
        { 5, 12 },
        { 18, 3 },
        { 31, 31 }
    };

    for (const auto& original : testCases)
    {
        Vec2 screen = IsometricCoord::TileToScreen(original.x, original.y, tw, th, origin);
        TilePos back = IsometricCoord::ScreenToTile(screen, tw, th, origin);
        DT_EXPECT_EQ(back.x, original.x);
        DT_EXPECT_EQ(back.y, original.y);
    }
}

DT_TEST(GridPathfinder_FindsPath)
{
    LotGridComponent lot;
    lot.Initialize(16, 16);

    TilePos start{ 1, 1 };
    TilePos goal{ 6, 6 };

    PathResult res = GridPathfinder::FindPath(lot, start, goal, false);
    DT_EXPECT_TRUE(res.found);
    DT_EXPECT_TRUE(!res.path.empty());
    DT_EXPECT_EQ(res.path.front().x, start.x);
    DT_EXPECT_EQ(res.path.front().y, start.y);
    DT_EXPECT_EQ(res.path.back().x, goal.x);
    DT_EXPECT_EQ(res.path.back().y, goal.y);

    // Verify adjacency of every step
    for (size_t i = 1; i < res.path.size(); ++i)
    {
        DT_EXPECT_EQ(res.path[i].ManhattanDistance(res.path[i - 1]), 1);
    }
}

DT_TEST(GridPathfinder_AvoidsObstacles)
{
    LotGridComponent lot;
    lot.Initialize(16, 16);

    // Wall from (4, 0) up to (4, 6)
    for (i32 y = 0; y <= 6; ++y)
    {
        LotGridSystem::SetTileBlocked(lot, 4, y, true);
    }

    TilePos start{ 2, 4 };
    TilePos goal{ 6, 4 };

    PathResult res = GridPathfinder::FindPath(lot, start, goal, false);
    DT_EXPECT_TRUE(res.found);

    // Ensure none of the path points lie on the wall
    for (const auto& p : res.path)
    {
        if (p.x == 4)
        {
            DT_EXPECT_TRUE(p.y > 6); // Must go around the wall top
        }
    }
}

DT_TEST(GridPathfinder_DetectsUnreachable)
{
    LotGridComponent lot;
    lot.Initialize(16, 16);

    // Completely enclose goal (5, 5) with walls
    TilePos goal{ 5, 5 };
    for (i32 dx = -1; dx <= 1; ++dx)
    {
        for (i32 dy = -1; dy <= 1; ++dy)
        {
            if (dx != 0 || dy != 0)
            {
                LotGridSystem::SetTileBlocked(lot, goal.x + dx, goal.y + dy, true);
            }
        }
    }

    TilePos start{ 1, 1 };
    PathResult res = GridPathfinder::FindPath(lot, start, goal, false);
    DT_EXPECT_TRUE(!res.found);
    DT_EXPECT_TRUE(res.path.empty());
}

DT_TEST(RoutingSlot_FindsValidApproach)
{
    TilePos bedRoot{ 10, 10 };

    RoutingSlotComponent comp;
    comp.footprint = { 2, 1 };
    comp.AddSlot(0, 1); // Side slot 1 -> (10, 11)
    comp.AddSlot(1, 1); // Side slot 2 -> (11, 11)

    TilePos simPos{ 9, 12 };
    auto slot1 = comp.FindNearestAvailableSlot(bedRoot, simPos);
    DT_EXPECT_TRUE(slot1.has_value());
    DT_EXPECT_EQ(slot1->x, 10);
    DT_EXPECT_EQ(slot1->y, 11);

    // Reserve first slot
    Entity sim1{ 42, 1 };
    DT_EXPECT_TRUE(comp.ReserveSlot(0, sim1));

    // Next nearest query should return side slot 2
    auto slot2 = comp.FindNearestAvailableSlot(bedRoot, simPos);
    DT_EXPECT_TRUE(slot2.has_value());
    DT_EXPECT_EQ(slot2->x, 11);
    DT_EXPECT_EQ(slot2->y, 11);

    // Release slot 1
    comp.ReleaseAllBy(sim1);
    auto slot3 = comp.FindNearestAvailableSlot(bedRoot, simPos);
    DT_EXPECT_TRUE(slot3.has_value());
    DT_EXPECT_EQ(slot3->x, 10);
}

DT_TEST(IsometricDepthSorter_Ordering)
{
    // Avatar 1 behind bed, Bed in middle, Avatar 2 in front of bed
    SortedSpriteEntry behindAvatar{ Entity{ 1, 0 }, 0, 4, 4, 2 }; // tile sum 8
    SortedSpriteEntry bedObject{ Entity{ 2, 0 }, 0, 5, 5, 2 };    // tile sum 10
    SortedSpriteEntry frontAvatar{ Entity{ 3, 0 }, 0, 6, 6, 2 };  // tile sum 12

    behindAvatar.depthKey = IsometricDepthSorter::CalculateDepthKey(behindAvatar.tileX, behindAvatar.tileY, behindAvatar.layer);
    bedObject.depthKey = IsometricDepthSorter::CalculateDepthKey(bedObject.tileX, bedObject.tileY, bedObject.layer);
    frontAvatar.depthKey = IsometricDepthSorter::CalculateDepthKey(frontAvatar.tileX, frontAvatar.tileY, frontAvatar.layer);

    std::vector<SortedSpriteEntry> entries = { frontAvatar, behindAvatar, bedObject };
    IsometricDepthSorter::Sort(entries);

    DT_EXPECT_EQ(entries[0].entity.index, static_cast<u32>(1)); // Behind Avatar first
    DT_EXPECT_EQ(entries[1].entity.index, static_cast<u32>(2)); // Bed second
    DT_EXPECT_EQ(entries[2].entity.index, static_cast<u32>(3)); // Front Avatar third
}
