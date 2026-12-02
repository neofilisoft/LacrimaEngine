#include "TestFramework.h"

#include "core/filesystem/FileSystem.h"
#include "core/serialization/Serialization.h"
#include "simulation/inventory/InventoryContainer.h"
#include "simulation/inventory/ItemRegistry.h"
#include "simulation/save/AutoSaveManager.h"
#include "simulation/world/SimulationWorld.h"

#include <filesystem>

using namespace lacrima;

DT_TEST(AutoSaveManager_RotatingSlotsAndQuickSave)
{
    const std::string tempDir = FileSystem::NormalizeSeparators(
        (std::filesystem::temp_directory_path() / "lacrima_test_autosave").string());

    std::error_code ec;
    std::filesystem::remove_all(tempDir, ec);
    save::SaveGameManager::SetSaveDirectory(tempDir);

    sim::SimulationWorld world(16);
    world.CreateEntity();

    save::AutoSaveManager mgr;
    mgr.SetMaxAutoSaveSlots(2);
    mgr.SetIntervalSeconds(60.0);

    DT_EXPECT_TRUE(!mgr.Update(30.0, world, 30));
    DT_EXPECT_TRUE(mgr.Update(30.0, world, 60)); // triggers autosave_0
    DT_EXPECT_TRUE(save::SaveGameManager::DoesSaveExist("autosave_0"));

    DT_EXPECT_TRUE(mgr.Update(60.0, world, 120)); // triggers autosave_1
    DT_EXPECT_TRUE(save::SaveGameManager::DoesSaveExist("autosave_1"));

    DT_EXPECT_TRUE(mgr.Update(60.0, world, 180)); // rotates back to autosave_0
    DT_EXPECT_EQ(mgr.GetNextAutoSaveIndex(), static_cast<u32>(1));

    save::GameSavePayload payload{};
    payload.customJsonData = "{\"quest\":\"intro\"}";
    DT_EXPECT_TRUE(mgr.QuickSave(world, payload, 185));

    sim::SimulationWorld loadedWorld(16);
    save::GameSavePayload loadedPayload{};
    DT_EXPECT_TRUE(mgr.QuickLoad(loadedWorld, loadedPayload));
    DT_EXPECT_EQ(loadedPayload.customJsonData, std::string("{\"quest\":\"intro\"}"));

    const auto autoList = save::AutoSaveManager::ListSlotsSorted(save::SaveSlotKind::Auto);
    DT_EXPECT_EQ(autoList.size(), static_cast<usize>(2));

    std::filesystem::remove_all(tempDir, ec);
}

DT_TEST(Inventory_DataDrivenRegistryAndSlotGridModes)
{
    auto& reg = inventory::ItemRegistry::Get();
    reg.Clear();

    inventory::ItemDefinition potion{};
    potion.stringId    = "potion_hp";
    potion.displayName = "Healing Potion";
    potion.category    = "Consumable";
    potion.maxStack    = 5;
    potion.weight      = 0.5f;
    potion.gridWidth   = 1;
    potion.gridHeight  = 1;
    potion.tags        = { StringID("heal"), StringID("usable") };
    potion.attributes["heal_amount"] = 50.0;
    DT_EXPECT_TRUE(reg.RegisterItem(potion));

    inventory::ItemDefinition sword{};
    sword.stringId    = "iron_sword";
    sword.displayName = "Iron Sword";
    sword.category    = "Weapon";
    sword.maxStack    = 1;
    sword.weight      = 3.0f;
    sword.gridWidth   = 1;
    sword.gridHeight  = 3;
    sword.tags        = { StringID("weapon") };
    sword.attributes["attack"] = 18.0;
    DT_EXPECT_TRUE(reg.RegisterItem(sword));

    // Slot-based mode with weight limit
    inventory::InventoryContainer bag(4, inventory::InventoryMode::SlotBased, 1, 1, 5.0f);
    DT_EXPECT_EQ(bag.AddItem(StringID("potion_hp"), 7), static_cast<u32>(7)); // 3.5 kg -> 2 slots (5 + 2)
    DT_EXPECT_NEAR(bag.GetTotalWeight(), 3.5f, 0.001f);
    DT_EXPECT_EQ(bag.AddItem(StringID("iron_sword"), 1), static_cast<u32>(0)); // 3.5 + 3.0 > 5.0 -> rejected

    DT_EXPECT_TRUE(bag.SplitStack(0, 2, 2));
    DT_EXPECT_EQ(bag.GetSlot(0)->count, static_cast<u32>(3));
    DT_EXPECT_EQ(bag.GetSlot(2)->count, static_cast<u32>(2));

    // Binary save/load round-trip
    BinaryWriter writer;
    bag.Save(writer);
    BinaryReader reader(writer.Data());
    inventory::InventoryContainer loadedBag;
    DT_EXPECT_TRUE(loadedBag.Load(reader));
    DT_EXPECT_EQ(loadedBag.GetItemCount(StringID("potion_hp")), static_cast<u32>(7));

    // Grid-based mode (2x3 grid)
    inventory::InventoryContainer gridBag(0, inventory::InventoryMode::GridBased, 2, 3, 0.0f);
    DT_EXPECT_EQ(gridBag.AddItem(StringID("iron_sword"), 1), static_cast<u32>(1));
    DT_EXPECT_EQ(gridBag.AddItem(StringID("iron_sword"), 1), static_cast<u32>(1));
    DT_EXPECT_EQ(gridBag.AddItem(StringID("iron_sword"), 1), static_cast<u32>(0)); // grid full
}
