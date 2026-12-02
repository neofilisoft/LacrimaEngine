#include "TestFramework.h"
#include "simulation/save/SaveGameManager.h"
#include "simulation/save/SaveGameTypes.h"
#include "simulation/world/SimulationWorld.h"
#include "simulation/grid/LotGridComponent.h"
#include "simulation/grid/LotGridSystem.h"
#include "simulation/interaction/RoutingSlotComponent.h"
#include "simulation/spatial/TransformComponent.h"

#include <filesystem>
#include <fstream>

using namespace lacrima;
using namespace lacrima::sim;
using namespace lacrima::save;

DT_TEST(SaveGameHeader_Integrity)
{
    SaveGameHeader header{};
    DT_EXPECT_EQ(header.magic, kSaveMagic);
    DT_EXPECT_EQ(header.version, kCurrentSaveVersion);
    DT_EXPECT_TRUE(sizeof(SaveGameHeader) >= 64);
}

DT_TEST(SaveGameManager_RoundtripWithCompressionAndLotGrid)
{
    // Configure test directory
    SaveGameManager::SetSaveDirectory("Saved/TestSaveGames");

    SimulationWorld world(32);

    // 1. Create simulated agents
    Entity sim1 = world.CreateEntity();
    TransformComponent* tr1 = world.Transforms().Get(sim1);
    if (!tr1) tr1 = &world.Transforms().Add(sim1);
    tr1->x = 12.5f;
    tr1->y = 34.0f;
    tr1->z = 0.0f;

    // 2. Create LotGrid with custom walls and floor tiles
    Entity lotEntity = world.CreateEntity();
    LotGridComponent& lot = world.LotGrids().Add(lotEntity);
    lot.Initialize(16, 16);
    LotGridSystem::SetTileBlocked(lot, 4, 4, true);
    lot.AddFlag(4, 4, TileFlag::HasWall);
    LotGridSystem::SetTileFloor(lot, 2, 3, 101);

    // 3. Create RoutingSlot
    Entity bedEntity = world.CreateEntity();
    RoutingSlotComponent& slotComp = world.RoutingSlots().Add(bedEntity);
    slotComp.footprint = { 2, 1 };
    slotComp.AddSlot(0, 1);
    slotComp.AddSlot(1, 1);
    slotComp.ReserveSlot(0, sim1);

    // 4. Construct game data payload
    GameSavePayload gameData{};
    gameData.simoleons = 48500;
    gameData.timeOfDay = 18.75f;
    gameData.dayIndex = 7;
    gameData.cameraPosX = 150.0f;
    gameData.cameraPosY = 220.0f;
    gameData.cameraZoom = 1.5f;
    gameData.customJsonData = "{\"neighborhood\":\"Willow Creek\",\"family\":\"Pleasant\"}";

    const std::string slotName = "AutoSave_Test";

    // 5. Save Game
    bool saveOk = SaveGameManager::SaveGameToSlot(slotName, world, gameData, 3600);
    DT_EXPECT_TRUE(saveOk);
    DT_EXPECT_TRUE(SaveGameManager::DoesSaveExist(slotName));

    // 6. Test Header Inspection (without full load)
    auto headerOpt = SaveGameManager::ReadSlotHeader(slotName);
    DT_EXPECT_TRUE(headerOpt.has_value());
    if (headerOpt.has_value())
    {
        DT_EXPECT_EQ(headerOpt->magic, kSaveMagic);
        DT_EXPECT_EQ(headerOpt->version, kCurrentSaveVersion);
        DT_EXPECT_EQ(headerOpt->totalPlayTimeSeconds, static_cast<u64>(3600));
        DT_EXPECT_TRUE(headerOpt->compressedSize > 0);
        DT_EXPECT_TRUE(headerOpt->uncompressedSize > headerOpt->compressedSize); // ZSTD compressed!
    }

    // 7. Load Game into fresh world
    SimulationWorld loadedWorld(32);
    GameSavePayload loadedData{};
    bool loadOk = SaveGameManager::LoadGameFromSlot(slotName, loadedWorld, loadedData);
    DT_EXPECT_TRUE(loadOk);

    // Verify GameSavePayload
    DT_EXPECT_EQ(loadedData.simoleons, static_cast<i64>(48500));
    DT_EXPECT_NEAR(loadedData.timeOfDay, 18.75f, 0.001f);
    DT_EXPECT_EQ(loadedData.dayIndex, static_cast<u32>(7));
    DT_EXPECT_NEAR(loadedData.cameraPosX, 150.0f, 0.001f);
    DT_EXPECT_NEAR(loadedData.cameraPosY, 220.0f, 0.001f);
    DT_EXPECT_NEAR(loadedData.cameraZoom, 1.5f, 0.001f);
    DT_EXPECT_EQ(loadedData.customJsonData, gameData.customJsonData);

    // Verify Agent Transform
    TransformComponent* loadedTr1 = loadedWorld.Transforms().Get(sim1);
    DT_EXPECT_TRUE(loadedTr1 != nullptr);
    if (loadedTr1)
    {
        DT_EXPECT_NEAR(loadedTr1->x, 12.5f, 0.001f);
        DT_EXPECT_NEAR(loadedTr1->y, 34.0f, 0.001f);
    }

    // Verify LotGrid
    LotGridComponent* loadedLot = loadedWorld.LotGrids().Get(lotEntity);
    DT_EXPECT_TRUE(loadedLot != nullptr);
    if (loadedLot)
    {
        DT_EXPECT_EQ(loadedLot->width, static_cast<u32>(16));
        DT_EXPECT_EQ(loadedLot->height, static_cast<u32>(16));
        DT_EXPECT_TRUE(!loadedLot->IsWalkable(4, 4));
        DT_EXPECT_TRUE((loadedLot->GetFlags(4, 4) & static_cast<u8>(TileFlag::HasWall)) != 0);
        DT_EXPECT_EQ(loadedLot->floorTextureIds[loadedLot->ToIndex(2, 3)], static_cast<u16>(101));
    }

    // Verify RoutingSlots
    RoutingSlotComponent* loadedSlots = loadedWorld.RoutingSlots().Get(bedEntity);
    DT_EXPECT_TRUE(loadedSlots != nullptr);
    if (loadedSlots)
    {
        DT_EXPECT_EQ(loadedSlots->slots.size(), static_cast<size_t>(2));
        DT_EXPECT_TRUE(loadedSlots->slots[0].isReserved);
        DT_EXPECT_EQ(loadedSlots->slots[0].reservedBy.index, sim1.index);
        DT_EXPECT_TRUE(!loadedSlots->slots[1].isReserved);
    }

    // 8. Test Slot Listing & Deletion
    auto slots = SaveGameManager::ListAllSaveSlots();
    DT_EXPECT_TRUE(!slots.empty());

    bool delOk = SaveGameManager::DeleteSaveSlot(slotName);
    DT_EXPECT_TRUE(delOk);
    DT_EXPECT_TRUE(!SaveGameManager::DoesSaveExist(slotName));
}

DT_TEST(SaveGameManager_RejectsUnsafeSlotNames)
{
    SaveGameManager::SetSaveDirectory("Saved/TestSaveGames");
    SimulationWorld world(1);
    GameSavePayload payload{};

    DT_EXPECT_TRUE(!SaveGameManager::SaveGameToSlot("../outside", world, payload));
    DT_EXPECT_TRUE(!SaveGameManager::SaveGameToSlot("..\\outside", world, payload));
    DT_EXPECT_TRUE(!SaveGameManager::SaveGameToSlot("C:\\outside", world, payload));
    DT_EXPECT_TRUE(!SaveGameManager::DoesSaveExist("../outside"));
    DT_EXPECT_TRUE(!SaveGameManager::DeleteSaveSlot("../outside"));
    DT_EXPECT_TRUE(!SaveGameManager::ReadSlotHeader("../outside").has_value());
}

DT_TEST(SaveGameManager_RejectsOversizedPayloadHeader)
{
    namespace fs = std::filesystem;

    const fs::path directory = "Saved/TestSaveGames";
    const fs::path filePath = directory / "oversized_header.sav";
    fs::create_directories(directory);

    SaveGameHeader header{};
    header.compressedSize = 0xFFFFFFFFu;
    header.uncompressedSize = 0xFFFFFFFFu;
    {
        std::ofstream output(filePath, std::ios::binary);
        output.write(reinterpret_cast<const char*>(&header), sizeof(header));
    }

    SaveGameManager::SetSaveDirectory(directory.string());
    SimulationWorld world(1);
    GameSavePayload payload{};
    DT_EXPECT_TRUE(!SaveGameManager::LoadGameFromSlot("oversized_header", world, payload));

    std::error_code error;
    fs::remove(filePath, error);
    DT_EXPECT_TRUE(!error);
}

DT_TEST(SimulationWorld_CloneAndPIEIsolation)
{
    SimulationWorld authoringWorld(32);

    Entity avatar = authoringWorld.CreateEntity();
    TransformComponent& tr = authoringWorld.Transforms().Add(avatar);
    tr.x = 10.0f;
    tr.y = 20.0f;

    // Clone into runtime world (PIE Play)
    auto runtimeWorld = authoringWorld.Clone();
    DT_EXPECT_TRUE(runtimeWorld != nullptr);

    TransformComponent* runtimeTr = runtimeWorld->Transforms().Get(avatar);
    DT_EXPECT_TRUE(runtimeTr != nullptr);
    DT_EXPECT_NEAR(runtimeTr->x, 10.0f, 0.001f);
    DT_EXPECT_NEAR(runtimeTr->y, 20.0f, 0.001f);

    // Mutate the runtime world
    runtimeTr->x = 999.0f;
    runtimeTr->y = 888.0f;
    runtimeWorld->CreateEntity(); // Spawn temporary runtime entity

    DT_EXPECT_EQ(runtimeWorld->LiveEntityCount(), authoringWorld.LiveEntityCount() + 1);

    // Verify Authoring World was NOT mutated (100% non-destructive PIE isolation)
    TransformComponent* authoringTr = authoringWorld.Transforms().Get(avatar);
    DT_EXPECT_NEAR(authoringTr->x, 10.0f, 0.001f);
    DT_EXPECT_NEAR(authoringTr->y, 20.0f, 0.001f);
    DT_EXPECT_EQ(authoringWorld.LiveEntityCount(), static_cast<size_t>(1));

    // Destroy runtime world (PIE Stop)
    runtimeWorld.reset();
    DT_EXPECT_TRUE(runtimeWorld == nullptr);

    // Authoring world is completely intact
    DT_EXPECT_NEAR(authoringTr->x, 10.0f, 0.001f);
}
