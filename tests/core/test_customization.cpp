// Copyright Neofilisoft. All Rights Reserved.
#include "TestFramework.h"
#include "core/customization/MutableCharacter.h"

#include <limits>

using namespace lacrima;

DT_TEST(MutableCharacter_UsesIndependentValidatedMaterialInstances)
{
    customization::MutableCharacter characterA;
    customization::MutableCharacter characterB;

    customization::WardrobePiece shirt{};
    shirt.slot = material::CharacterMaterialSlot::UpperBody;
    shirt.assetId = "wardrobe/shirt_blue";
    shirt.parameters.baseColor = Vec4(0.1f, 0.2f, 0.9f, 1.0f);
    shirt.parameters.metallic = 3.0f;
    shirt.parameters.roughness = 0.0f;

    DT_EXPECT_TRUE(characterA.Equip(shirt));
    DT_EXPECT_TRUE(characterB.Equip(shirt));
    material::MaterialInstance* materialA = characterA.GetMaterial(material::CharacterMaterialSlot::UpperBody);
    const material::MaterialInstance* materialB = characterB.GetMaterial(material::CharacterMaterialSlot::UpperBody);
    DT_EXPECT_TRUE(materialA != nullptr && materialB != nullptr);
    if (materialA && materialB)
    {
        DT_EXPECT_NEAR(materialA->Parameters().metallic, 1.0f, 0.001f);
        DT_EXPECT_NEAR(materialA->Parameters().roughness, 0.04f, 0.001f);

        material::PBRParameters changed = materialA->Parameters();
        changed.baseColor = Vec4(0.9f, 0.1f, 0.1f, 1.0f);
        DT_EXPECT_TRUE(materialA->SetParameters(changed));
        DT_EXPECT_NEAR(materialB->Parameters().baseColor.z, 0.9f, 0.001f);

        changed.baseColor.x = std::numeric_limits<f32>::quiet_NaN();
        DT_EXPECT_TRUE(!materialA->SetParameters(changed));
    }
    DT_EXPECT_TRUE(characterA.Unequip(material::CharacterMaterialSlot::UpperBody));
    DT_EXPECT_TRUE(characterA.GetMaterial(material::CharacterMaterialSlot::UpperBody) == nullptr);
}
