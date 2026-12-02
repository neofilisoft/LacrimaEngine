// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/customization/MutableCharacter.h"
#include "core/math/Math.h"
#include "core/platform/Types.h"
#include "core/string/StringID.h"
#include "simulation/animation/SkeletalMeshComponent.h"
#include "simulation/inventory/InventoryContainer.h"

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace lacrima
{
    class BinaryWriter;
    class BinaryReader;
}

namespace lacrima::customization
{
    // Defines a named equipment slot for a game (e.g. "Head", "MainHand", "Body").
    // Games register slots via data/runtime without hardcoding slot enums in engine.
    struct EquipmentSlotDef
    {
        StringID slotId;
        std::string name;
        std::vector<StringID> allowedTags; // Empty = accepts any item
        std::optional<material::CharacterMaterialSlot> materialSlot;
        std::string attachBoneName;
        Vec3 attachOffset{ 0.0f, 0.0f, 0.0f };
    };

    struct EquippedItemEntry
    {
        StringID itemId;
        std::string visualAssetId;
        material::PBRParameters materialParams{};
        std::unordered_map<std::string, f64> instanceAttributes;
    };

    struct EquipmentChangedEvent
    {
        StringID slotId;
        StringID oldItemId;
        StringID newItemId;
    };

    using EquipmentCallback = std::function<void(const EquipmentChangedEvent&)>;

    class EquipmentLoadout
    {
    public:
        bool RegisterSlot(EquipmentSlotDef def);
        bool HasSlot(StringID slotId) const;
        const EquipmentSlotDef* GetSlotDef(StringID slotId) const;

        // Equips `itemId` into `slotId`. If `inventory` is provided, consumes 1 from
        // inventory and returns any previously equipped item to inventory.
        bool Equip(StringID slotId,
                   StringID itemId,
                   inventory::InventoryContainer* inventory = nullptr,
                   MutableCharacter* mutableChar = nullptr);

        bool Unequip(StringID slotId,
                     inventory::InventoryContainer* inventory = nullptr,
                     MutableCharacter* mutableChar = nullptr);

        const EquippedItemEntry* GetEquipped(StringID slotId) const;
        bool IsSlotOccupied(StringID slotId) const;

        // Aggregates a numeric attribute (e.g. "attack", "defense") across all equipped items.
        f64 GetAggregatedAttribute(const std::string& attrName) const;

        // Computes world transform for a 3D socket attachment on a SkeletalMeshComponent.
        Mat4 ComputeSocketWorldTransform(StringID slotId,
                                         const sim::SkeletalMeshComponent& skelComp,
                                         const Mat4& entityWorldTransform) const;

        u64 AddListener(EquipmentCallback cb);
        void RemoveListener(u64 listenerId);

        void Save(BinaryWriter& writer) const;
        bool Load(BinaryReader& reader);

    private:
        void SyncMutableCharacterSlot(const EquipmentSlotDef& def,
                                      const EquippedItemEntry* entry,
                                      MutableCharacter* mutableChar) const;
        void Notify(const EquipmentChangedEvent& evt) const;

        std::unordered_map<StringID, EquipmentSlotDef>  m_slotDefs;
        std::unordered_map<StringID, EquippedItemEntry> m_equipped;

        struct ListenerEntry
        {
            u64 id = 0;
            EquipmentCallback callback;
        };
        std::vector<ListenerEntry> m_listeners;
        u64 m_nextListenerId = 1;
    };

    // Serializable character appearance profile (morphs, color tints, 2D layered sprites).
    class CharacterAppearanceProfile
    {
    public:
        void SetPresetId(std::string presetId) { m_presetId = std::move(presetId); }
        const std::string& GetPresetId() const { return m_presetId; }

        void SetMorphWeight(const std::string& morphName, f32 weight);
        f32 GetMorphWeight(const std::string& morphName, f32 defaultVal = 0.0f) const;

        void SetSlotColor(material::CharacterMaterialSlot slot, const Vec4& rgba);
        std::optional<Vec4> GetSlotColor(material::CharacterMaterialSlot slot) const;

        // 2D / HD-2D paper-doll layer asset overrides keyed by layer name.
        void SetSpriteLayer(const std::string& layerName, std::string spriteAssetId);
        std::string GetSpriteLayer(const std::string& layerName) const;

        // Applies stored slot tints onto a live MutableCharacter's equipped materials.
        void ApplyTo(MutableCharacter& character) const;

        void Save(BinaryWriter& writer) const;
        bool Load(BinaryReader& reader);

    private:
        std::string m_presetId;
        std::unordered_map<std::string, f32> m_morphWeights;
        std::unordered_map<u8, Vec4> m_slotColors;
        std::unordered_map<std::string, std::string> m_spriteLayers;
    };
}
