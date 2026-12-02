#include "TestFramework.h"
#include "simulation/raycast/GridRaycastScene.h"

using namespace lacrima;
using namespace lacrima::sim;

namespace lacrima::test
{
    DT_TEST(GridRaycastScene_HitsVerticalWallAndPreservesTexture)
    {
        GridRaycastScene scene;
        scene.Resize(8, 8, true);
        scene.SetCell(4, 3, 7);

        const Raycast2DHit hit = scene.Cast(2.5f, 3.25f, 1.0f, 0.0f, 20.0f);
        DT_EXPECT_TRUE(hit.hit);
        DT_EXPECT_NEAR(hit.distance, 1.5f, 0.001f);
        DT_EXPECT_EQ(hit.cellX, 4);
        DT_EXPECT_EQ(hit.cellY, 3);
        DT_EXPECT_EQ(hit.textureIndex, static_cast<u16>(7));
        DT_EXPECT_EQ(hit.side, RaycastSide::Vertical);
        DT_EXPECT_NEAR(hit.wallU, 0.25f, 0.001f);
    }

    DT_TEST(GridRaycastScene_StopsAtMaxDistance)
    {
        GridRaycastScene scene;
        scene.Resize(8, 8, false);
        scene.SetCell(4, 3, 1);

        const Raycast2DHit hit = scene.Cast(2.5f, 3.5f, 1.0f, 0.0f, 1.0f);
        DT_EXPECT_TRUE(!hit.hit);
    }

    DT_TEST(GridRaycastScene_CastColumnsUsesStableScreenOrder)
    {
        GridRaycastScene scene;
        scene.Resize(12, 8, true);
        scene.SetCell(6, 3, 9);

        const auto columns = scene.CastColumns(3.5f, 3.5f,
                                               1.0f, 0.0f,
                                               0.0f, 0.66f,
                                               5, 30.0f);
        DT_EXPECT_EQ(columns.size(), static_cast<usize>(5));
        DT_EXPECT_TRUE(columns[0].hit);
        DT_EXPECT_TRUE(columns[4].hit);
        DT_EXPECT_EQ(columns[2].textureIndex, static_cast<u16>(9));
        DT_EXPECT_TRUE(columns[0].distance > columns[2].distance);
        DT_EXPECT_TRUE(columns[4].distance > columns[2].distance);
    }

    DT_TEST(GridRaycastScene_HitsHorizontalWallWithNormalizedDirection)
    {
        GridRaycastScene scene;
        scene.Resize(8, 8, false);
        scene.SetCell(2, 5, 3);

        const Raycast2DHit hit = scene.Cast(2.25f, 2.5f, 0.0f, 4.0f, 20.0f);
        DT_EXPECT_TRUE(hit.hit);
        DT_EXPECT_NEAR(hit.distance, 2.5f, 0.001f);
        DT_EXPECT_EQ(hit.side, RaycastSide::Horizontal);
        DT_EXPECT_EQ(hit.textureIndex, static_cast<u16>(3));
    }
    DT_TEST(GridRaycastScene_LoadsAsciiMapAsset)
    {
        GridRaycastScene scene;
        DT_EXPECT_TRUE(scene.LoadAsciiFile("tests/simulation/fixtures/raycast_map.txt"));
        DT_EXPECT_EQ(scene.Width(), static_cast<u32>(5));
        DT_EXPECT_EQ(scene.Height(), static_cast<u32>(5));
        DT_EXPECT_TRUE(scene.IsSolid(0, 0));
        DT_EXPECT_EQ(scene.TextureAt(2, 2), static_cast<u16>(2));
        DT_EXPECT_TRUE(!scene.IsSolid(2, 1));
    }
}


