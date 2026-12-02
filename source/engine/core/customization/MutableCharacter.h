// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/material/MaterialInstance.h"

#include <array>
#include <optional>
#include <string>

namespace lacrima::customization
{
    struct WardrobePiece
    {
        material::CharacterMaterialSlot slot = material::CharacterMaterialSlot::UpperBody;
        std::string assetId;
        material::PBRParameters parameters{};
    };

    // Runtime wardrobe state. This owns per-character material instances and
    // therefore does not mutate shared assets when one character changes.
    class MutableCharacter
    {
    public:
        bool Equip(const WardrobePiece& piece);
        bool Unequip(material::CharacterMaterialSlot slot);
        const material::MaterialInstance* GetMaterial(material::CharacterMaterialSlot slot) const;
        material::MaterialInstance* GetMaterial(material::CharacterMaterialSlot slot);

    private:
        static constexpr usize kSlotCount = static_cast<usize>(material::CharacterMaterialSlot::Count);
        std::array<std::optional<material::MaterialInstance>, kSlotCount> m_materials{};
    };
}
