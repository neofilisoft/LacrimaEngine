// Copyright Neofilisoft. All Rights Reserved.
#include "simulation/customization/EquipmentSystem.h"

#include "core/serialization/Serialization.h"
#include "simulation/inventory/ItemRegistry.h"

#include <algorithm>

namespace lacrima::customization
{
    bool EquipmentLoadout::RegisterSlot(EquipmentSlotDef def)
    {
        if (def.name.empty() && !static_cast<bool>(def.slotId)) return false;
        if (!static_cast<bool>(def.slotId)) def.slotId = StringID(def.name);
        m_slotDefs[def.slotId] = std::move(def);
        return true;
    }

    bool EquipmentLoadout::HasSlot(StringID slotId) const
    {
        return m_slotDefs.find(slotId) != m_slotDefs.end();
    }

    const EquipmentSlotDef* EquipmentLoadout::GetSlotDef(StringID slotId) const
    {
        auto it = m_slotDefs.find(slotId);
        return it != m_slotDefs.end() ? &it->second : nullptr;
    }

    bool EquipmentLoadout::Equip(StringID slotId,
                                 StringID itemId,
                                 inventory::InventoryContainer* inventory,
                                 MutableCharacter* mutableChar)
    {
        const EquipmentSlotDef* slotDef = GetSlotDef(slotId);
        if (!slotDef || !static_cast<bool>(itemId)) return false;

        const inventory::ItemDefinition* itemDef = inventory::ItemRegistry::Get().Find(itemId);

        // Validate allowed tags when slot restricts item types.
        if (!slotDef->allowedTags.empty())
        {
            if (!itemDef) return false;
            bool tagMatched = false;
            for (const StringID& allowed : slotDef->allowedTags)
            {
                if (itemDef->HasTag(allowed))
                {
                    tagMatched = true;
                    break;
                }
            }
            if (!tagMatched) return false;
        }

        // Verify inventory has the item before mutating state.
        if (inventory && !inventory->HasItem(itemId, 1))
        {
            return false;
        }

        StringID oldItemId{};
        auto prevIt = m_equipped.find(slotId);
        if (prevIt != m_equipped.end())
        {
            oldItemId = prevIt->second.itemId;
            if (inventory && static_cast<bool>(oldItemId))
            {
                if (inventory->AddItem(oldItemId, 1) == 0)
                {
                    return false; // Inventory full, cannot swap safely.
                }
            }
        }

        if (inventory)
        {
            inventory->RemoveItem(itemId, 1);
        }

        EquippedItemEntry entry{};
        entry.itemId = itemId;
        if (itemDef)
        {
            entry.visualAssetId = itemDef->GetMetadata("visual_asset", itemDef->iconAsset);
            if (entry.visualAssetId.empty()) entry.visualAssetId = itemDef->stringId;
            entry.materialParams.baseColor = {
                static_cast<f32>(itemDef->GetAttribute("color_r", 1.0)),
                static_cast<f32>(itemDef->GetAttribute("color_g", 1.0)),
                static_cast<f32>(itemDef->GetAttribute("color_b", 1.0)),
                static_cast<f32>(itemDef->GetAttribute("color_a", 1.0))
            };
        }

        m_equipped[slotId] = entry;
        SyncMutableCharacterSlot(*slotDef, &m_equipped[slotId], mutableChar);
        Notify({ slotId, oldItemId, itemId });
        return true;
    }

    bool EquipmentLoadout::Unequip(StringID slotId,
                                   inventory::InventoryContainer* inventory,
                                   MutableCharacter* mutableChar)
    {
        const EquipmentSlotDef* slotDef = GetSlotDef(slotId);
        auto it = m_equipped.find(slotId);
        if (!slotDef || it == m_equipped.end()) return false;

        const StringID oldItemId = it->second.itemId;
        if (inventory && static_cast<bool>(oldItemId))
        {
            if (inventory->AddItem(oldItemId, 1) == 0)
            {
                return false;
            }
        }

        m_equipped.erase(it);
        SyncMutableCharacterSlot(*slotDef, nullptr, mutableChar);
        Notify({ slotId, oldItemId, StringID{} });
        return true;
    }

    const EquippedItemEntry* EquipmentLoadout::GetEquipped(StringID slotId) const
    {
        auto it = m_equipped.find(slotId);
        return it != m_equipped.end() ? &it->second : nullptr;
    }

    bool EquipmentLoadout::IsSlotOccupied(StringID slotId) const
    {
        return m_equipped.find(slotId) != m_equipped.end();
    }

    f64 EquipmentLoadout::GetAggregatedAttribute(const std::string& attrName) const
    {
        f64 sum = 0.0;
        const auto& reg = inventory::ItemRegistry::Get();

        for (const auto& [slotId, entry] : m_equipped)
        {
            auto instIt = entry.instanceAttributes.find(attrName);
            if (instIt != entry.instanceAttributes.end())
            {
                sum += instIt->second;
            }
            else if (const inventory::ItemDefinition* def = reg.Find(entry.itemId))
            {
                sum += def->GetAttribute(attrName, 0.0);
            }
        }
        return sum;
    }

    Mat4 EquipmentLoadout::ComputeSocketWorldTransform(StringID slotId,
                                                       const sim::SkeletalMeshComponent& skelComp,
                                                       const Mat4& entityWorldTransform) const
    {
        const EquipmentSlotDef* def = GetSlotDef(slotId);
        if (!def) return entityWorldTransform;

        Mat4 boneTransform = Mat4::Identity();
        if (skelComp.skeleton && !def->attachBoneName.empty())
        {
            const i32 boneIdx = skelComp.skeleton->FindBoneIndex(def->attachBoneName);
            if (boneIdx >= 0 && static_cast<usize>(boneIdx) < skelComp.boneMatrices.size())
            {
                boneTransform = skelComp.boneMatrices[static_cast<usize>(boneIdx)];
            }
        }

        const Mat4 localOffset = Mat4::Translation(def->attachOffset);
        return entityWorldTransform * boneTransform * localOffset;
    }

    void EquipmentLoadout::SyncMutableCharacterSlot(const EquipmentSlotDef& def,
                                                    const EquippedItemEntry* entry,
                                                    MutableCharacter* mutableChar) const
    {
        if (!mutableChar || !def.materialSlot.has_value()) return;

        if (entry && !entry->visualAssetId.empty())
        {
            WardrobePiece piece{};
            piece.slot       = *def.materialSlot;
            piece.assetId    = entry->visualAssetId;
            piece.parameters = entry->materialParams;
            mutableChar->Equip(piece);
        }
        else
        {
            mutableChar->Unequip(*def.materialSlot);
        }
    }

    u64 EquipmentLoadout::AddListener(EquipmentCallback cb)
    {
        const u64 id = m_nextListenerId++;
        m_listeners.push_back({ id, std::move(cb) });
        return id;
    }

    void EquipmentLoadout::RemoveListener(u64 listenerId)
    {
        for (usize i = 0; i < m_listeners.size(); ++i)
        {
            if (m_listeners[i].id == listenerId)
            {
                m_listeners.erase(m_listeners.begin() + static_cast<isize>(i));
                return;
            }
        }
    }

    void EquipmentLoadout::Notify(const EquipmentChangedEvent& evt) const
    {
        const auto copy = m_listeners;
        for (const auto& entry : copy)
        {
            if (entry.callback) entry.callback(evt);
        }
    }

    void EquipmentLoadout::Save(BinaryWriter& writer) const
    {
        writer.WritePrimitive<u32>(static_cast<u32>(m_equipped.size()));
        for (const auto& [slotId, entry] : m_equipped)
        {
            writer.WritePrimitive<u64>(slotId.Value());
            writer.WritePrimitive<u64>(entry.itemId.Value());
            writer.WriteString(entry.visualAssetId);
            writer.WritePrimitive<f32>(entry.materialParams.baseColor.x);
            writer.WritePrimitive<f32>(entry.materialParams.baseColor.y);
            writer.WritePrimitive<f32>(entry.materialParams.baseColor.z);
            writer.WritePrimitive<f32>(entry.materialParams.baseColor.w);
            writer.WritePrimitive<u32>(static_cast<u32>(entry.instanceAttributes.size()));
            for (const auto& [k, v] : entry.instanceAttributes)
            {
                writer.WriteString(k);
                writer.WritePrimitive<f64>(v);
            }
        }
    }

    bool EquipmentLoadout::Load(BinaryReader& reader)
    {
        const u32 count = reader.ReadPrimitive<u32>();
        if (reader.HasError()) return false;

        m_equipped.clear();
        for (u32 i = 0; i < count; ++i)
        {
            const StringID slotId(reader.ReadPrimitive<u64>());
            EquippedItemEntry entry{};
            entry.itemId = StringID(reader.ReadPrimitive<u64>());
            entry.visualAssetId = reader.ReadString();
            entry.materialParams.baseColor.x = reader.ReadPrimitive<f32>();
            entry.materialParams.baseColor.y = reader.ReadPrimitive<f32>();
            entry.materialParams.baseColor.z = reader.ReadPrimitive<f32>();
            entry.materialParams.baseColor.w = reader.ReadPrimitive<f32>();

            const u32 attrCount = reader.ReadPrimitive<u32>();
            if (reader.HasError()) return false;
            for (u32 a = 0; a < attrCount; ++a)
            {
                std::string k = reader.ReadString();
                const f64 v = reader.ReadPrimitive<f64>();
                if (reader.HasError()) return false;
                entry.instanceAttributes[std::move(k)] = v;
            }
            m_equipped[slotId] = std::move(entry);
        }
        return !reader.HasError();
    }

    void CharacterAppearanceProfile::SetMorphWeight(const std::string& morphName, f32 weight)
    {
        m_morphWeights[morphName] = std::clamp(weight, 0.0f, 1.0f);
    }

    f32 CharacterAppearanceProfile::GetMorphWeight(const std::string& morphName, f32 defaultVal) const
    {
        auto it = m_morphWeights.find(morphName);
        return it != m_morphWeights.end() ? it->second : defaultVal;
    }

    void CharacterAppearanceProfile::SetSlotColor(material::CharacterMaterialSlot slot, const Vec4& rgba)
    {
        m_slotColors[static_cast<u8>(slot)] = rgba;
    }

    std::optional<Vec4> CharacterAppearanceProfile::GetSlotColor(material::CharacterMaterialSlot slot) const
    {
        auto it = m_slotColors.find(static_cast<u8>(slot));
        if (it == m_slotColors.end()) return std::nullopt;
        return it->second;
    }

    void CharacterAppearanceProfile::SetSpriteLayer(const std::string& layerName, std::string spriteAssetId)
    {
        m_spriteLayers[layerName] = std::move(spriteAssetId);
    }

    std::string CharacterAppearanceProfile::GetSpriteLayer(const std::string& layerName) const
    {
        auto it = m_spriteLayers.find(layerName);
        return it != m_spriteLayers.end() ? it->second : "";
    }

    void CharacterAppearanceProfile::ApplyTo(MutableCharacter& character) const
    {
        for (const auto& [slotRaw, color] : m_slotColors)
        {
            const auto slot = static_cast<material::CharacterMaterialSlot>(slotRaw);
            if (material::MaterialInstance* mat = character.GetMaterial(slot))
            {
                material::PBRParameters params = mat->Parameters();
                params.baseColor = color;
                mat->SetParameters(params);
            }
        }
    }

    void CharacterAppearanceProfile::Save(BinaryWriter& writer) const
    {
        writer.WriteString(m_presetId);

        writer.WritePrimitive<u32>(static_cast<u32>(m_morphWeights.size()));
        for (const auto& [k, v] : m_morphWeights)
        {
            writer.WriteString(k);
            writer.WritePrimitive<f32>(v);
        }

        writer.WritePrimitive<u32>(static_cast<u32>(m_slotColors.size()));
        for (const auto& [slotRaw, col] : m_slotColors)
        {
            writer.WritePrimitive<u8>(slotRaw);
            writer.WritePrimitive<f32>(col.x);
            writer.WritePrimitive<f32>(col.y);
            writer.WritePrimitive<f32>(col.z);
            writer.WritePrimitive<f32>(col.w);
        }

        writer.WritePrimitive<u32>(static_cast<u32>(m_spriteLayers.size()));
        for (const auto& [layer, asset] : m_spriteLayers)
        {
            writer.WriteString(layer);
            writer.WriteString(asset);
        }
    }

    bool CharacterAppearanceProfile::Load(BinaryReader& reader)
    {
        m_presetId = reader.ReadString();

        const u32 morphCount = reader.ReadPrimitive<u32>();
        if (reader.HasError()) return false;
        m_morphWeights.clear();
        for (u32 i = 0; i < morphCount; ++i)
        {
            std::string k = reader.ReadString();
            const f32 v = reader.ReadPrimitive<f32>();
            if (reader.HasError()) return false;
            m_morphWeights[std::move(k)] = v;
        }

        const u32 colorCount = reader.ReadPrimitive<u32>();
        if (reader.HasError()) return false;
        m_slotColors.clear();
        for (u32 i = 0; i < colorCount; ++i)
        {
            const u8 slotRaw = reader.ReadPrimitive<u8>();
            Vec4 col{};
            col.x = reader.ReadPrimitive<f32>();
            col.y = reader.ReadPrimitive<f32>();
            col.z = reader.ReadPrimitive<f32>();
            col.w = reader.ReadPrimitive<f32>();
            if (reader.HasError()) return false;
            m_slotColors[slotRaw] = col;
        }

        const u32 layerCount = reader.ReadPrimitive<u32>();
        if (reader.HasError()) return false;
        m_spriteLayers.clear();
        for (u32 i = 0; i < layerCount; ++i)
        {
            std::string layer = reader.ReadString();
            std::string asset = reader.ReadString();
            if (reader.HasError()) return false;
            m_spriteLayers[std::move(layer)] = std::move(asset);
        }

        return !reader.HasError();
    }
}
