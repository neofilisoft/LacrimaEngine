// Copyright Neofilisoft. All Rights Reserved.
#include "core/customization/MutableCharacter.h"

namespace lacrima::customization
{
    bool MutableCharacter::Equip(const WardrobePiece& piece)
    {
        if (piece.assetId.empty()) return false;

        const usize index = static_cast<usize>(piece.slot);
        if (index >= kSlotCount) return false;

        material::MaterialInstance instance(piece.assetId);
        if (!instance.SetParameters(piece.parameters)) return false;
        m_materials[index] = std::move(instance);
        return true;
    }

    bool MutableCharacter::Unequip(material::CharacterMaterialSlot slot)
    {
        const usize index = static_cast<usize>(slot);
        if (index >= kSlotCount || !m_materials[index].has_value()) return false;
        m_materials[index].reset();
        return true;
    }

    const material::MaterialInstance* MutableCharacter::GetMaterial(material::CharacterMaterialSlot slot) const
    {
        const usize index = static_cast<usize>(slot);
        return index < kSlotCount && m_materials[index] ? &*m_materials[index] : nullptr;
    }

    material::MaterialInstance* MutableCharacter::GetMaterial(material::CharacterMaterialSlot slot)
    {
        const usize index = static_cast<usize>(slot);
        return index < kSlotCount && m_materials[index] ? &*m_materials[index] : nullptr;
    }
}
