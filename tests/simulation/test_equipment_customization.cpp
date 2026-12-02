#include "TestFramework.h"

#include "core/serialization/Serialization.h"
#include "simulation/customization/EquipmentSystem.h"
#include "simulation/inventory/ItemRegistry.h"

using namespace lacrima;

DT_TEST(EquipmentLoadout_EquipSwapStatsAndPersistence)
{
    auto& reg = inventory::ItemRegistry::Get();
    reg.Clear();

    inventory::ItemDefinition sword{};
    sword.stringId   = "steel_blade";
    sword.displayName = "Steel Blade";
    sword.maxStack   = 1;
    sword.tags       = { StringID("weapon") };
    sword.attributes["attack"] = 25.0;
    reg.RegisterItem(sword);

    inventory::ItemDefinition robe{};
    robe.stringId   = "mage_robe";
    robe.displayName = "Mage Robe";
    robe.maxStack   = 1;
    robe.tags       = { StringID("armor_body") };
    robe.attributes["defense"] = 12.0;
    robe.metadata["visual_asset"] = "meshes/mage_robe";
    reg.RegisterItem(robe);

    inventory::InventoryContainer bag(8, inventory::InventoryMode::SlotBased);
    bag.AddItem(StringID("steel_blade"), 1);
    bag.AddItem(StringID("mage_robe"), 1);

    customization::EquipmentLoadout loadout;
    loadout.RegisterSlot({ StringID("MainHand"), "MainHand", { StringID("weapon") }, std::nullopt, "hand_r", { 0.1f, 0.0f, 0.0f } });
    loadout.RegisterSlot({ StringID("Body"), "Body", { StringID("armor_body") }, material::CharacterMaterialSlot::UpperBody, "", {} });

    customization::MutableCharacter character;

    // Rejects wrong tag in Body slot
    DT_EXPECT_TRUE(!loadout.Equip(StringID("Body"), StringID("steel_blade"), &bag, &character));
    DT_EXPECT_TRUE(bag.HasItem(StringID("steel_blade"), 1));

    // Equips valid items and removes them from bag
    DT_EXPECT_TRUE(loadout.Equip(StringID("MainHand"), StringID("steel_blade"), &bag, &character));
    DT_EXPECT_TRUE(loadout.Equip(StringID("Body"), StringID("mage_robe"), &bag, &character));
    DT_EXPECT_TRUE(!bag.HasItem(StringID("steel_blade"), 1));
    DT_EXPECT_TRUE(character.GetMaterial(material::CharacterMaterialSlot::UpperBody) != nullptr);

    DT_EXPECT_NEAR(loadout.GetAggregatedAttribute("attack"), 25.0, 0.001);
    DT_EXPECT_NEAR(loadout.GetAggregatedAttribute("defense"), 12.0, 0.001);

    // Save/Load round-trip
    BinaryWriter writer;
    loadout.Save(writer);
    BinaryReader reader(writer.Data());
    customization::EquipmentLoadout loadedLoadout;
    DT_EXPECT_TRUE(loadedLoadout.Load(reader));
    DT_EXPECT_TRUE(loadedLoadout.IsSlotOccupied(StringID("MainHand")));
    DT_EXPECT_TRUE(loadedLoadout.IsSlotOccupied(StringID("Body")));

    // Unequip returns item to bag and clears MutableCharacter slot
    DT_EXPECT_TRUE(loadout.Unequip(StringID("Body"), &bag, &character));
    DT_EXPECT_TRUE(bag.HasItem(StringID("mage_robe"), 1));
    DT_EXPECT_TRUE(character.GetMaterial(material::CharacterMaterialSlot::UpperBody) == nullptr);
}

DT_TEST(CharacterAppearanceProfile_ApplyAndSerialize)
{
    customization::CharacterAppearanceProfile profile;
    profile.SetPresetId("scholar_01");
    profile.SetMorphWeight("height", 0.75f);
    profile.SetSlotColor(material::CharacterMaterialSlot::Hair, { 0.2f, 0.4f, 0.9f, 1.0f });
    profile.SetSpriteLayer("cloak", "sprites/cloak_blue");

    customization::MutableCharacter character;
    character.Equip({ material::CharacterMaterialSlot::Hair, "hair_short", {} });
    profile.ApplyTo(character);

    const auto* hairMat = character.GetMaterial(material::CharacterMaterialSlot::Hair);
    DT_EXPECT_TRUE(hairMat != nullptr);
    DT_EXPECT_NEAR(hairMat->Parameters().baseColor.z, 0.9f, 0.001f);

    BinaryWriter writer;
    profile.Save(writer);
    BinaryReader reader(writer.Data());
    customization::CharacterAppearanceProfile loaded;
    DT_EXPECT_TRUE(loaded.Load(reader));
    DT_EXPECT_EQ(loaded.GetPresetId(), std::string("scholar_01"));
    DT_EXPECT_NEAR(loaded.GetMorphWeight("height"), 0.75f, 0.001f);
    DT_EXPECT_EQ(loaded.GetSpriteLayer("cloak"), std::string("sprites/cloak_blue"));
}
