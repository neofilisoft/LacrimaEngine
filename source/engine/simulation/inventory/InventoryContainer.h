// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "simulation/inventory/ItemDefinition.h"

#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace lacrima
{
    class BinaryWriter;
    class BinaryReader;
}

namespace lacrima::inventory
{
    enum class InventoryMode : u8
    {
        SlotBased = 0,   // Fixed array of slots (hotbar, standard bag)
        GridBased = 1    // 2D spatial grid with item width/height footprints
    };

    enum class InventorySortMode : u8
    {
        ByName = 0,
        ByCategory,
        ByWeightDesc,
        ByCountDesc
    };

    struct InventoryChangeEvent
    {
        enum class Kind : u8 { Added, Removed, Moved, Swapped, Sorted, Cleared };
        Kind kind = Kind::Added;
        StringID itemId;
        u32 count = 0;
        u32 slotIndex = 0;
    };

    using InventoryCallback = std::function<void(const InventoryChangeEvent&)>;

    class InventoryContainer
    {
    public:
        explicit InventoryContainer(u32 capacity = 24,
                                    InventoryMode mode = InventoryMode::SlotBased,
                                    u32 gridWidth = 6,
                                    u32 gridHeight = 4,
                                    f32 maxWeight = 0.0f);

        InventoryMode GetMode() const { return m_mode; }
        u32 GetSlotCapacity() const { return static_cast<u32>(m_slots.size()); }
        u32 GetGridWidth() const { return m_gridWidth; }
        u32 GetGridHeight() const { return m_gridHeight; }

        f32 GetMaxWeight() const { return m_maxWeight; }
        void SetMaxWeight(f32 maxWeight) { m_maxWeight = maxWeight; }
        f32 GetTotalWeight() const;

        // Adds `count` of `itemId`. Returns the number of items actually added.
        u32 AddItem(StringID itemId, u32 count = 1);
        // Removes up to `count` of `itemId`. Returns the number of items actually removed.
        u32 RemoveItem(StringID itemId, u32 count = 1);
        // Removes from a specific slot index.
        u32 RemoveFromSlot(u32 slotIndex, u32 count = 1);

        bool SwapSlots(u32 slotA, u32 slotB);
        bool SplitStack(u32 sourceSlot, u32 splitCount, u32 targetSlot);
        bool MoveToGrid(u32 slotIndex, u32 targetX, u32 targetY, bool rotated = false);
        void Sort(InventorySortMode sortMode);
        void Clear();

        u32 GetItemCount(StringID itemId) const;
        bool HasItem(StringID itemId, u32 minCount = 1) const;
        std::vector<u32> FindSlotsByTag(StringID tag) const;
        const ItemStack* GetSlot(u32 slotIndex) const;
        const std::vector<ItemStack>& GetSlots() const { return m_slots; }

        u64 AddListener(InventoryCallback cb);
        void RemoveListener(u64 listenerId);

        void Save(BinaryWriter& writer) const;
        bool Load(BinaryReader& reader);

    private:
        bool CanFitInGrid(u32 x, u32 y, u32 w, u32 h, std::optional<u32> ignoreSlot = std::nullopt) const;
        bool FindFreeGridCell(u32 w, u32 h, u32& outX, u32& outY) const;
        void Notify(const InventoryChangeEvent& evt) const;

        InventoryMode m_mode = InventoryMode::SlotBased;
        u32 m_gridWidth  = 6;
        u32 m_gridHeight = 4;
        f32 m_maxWeight  = 0.0f; // 0 = unlimited
        std::vector<ItemStack> m_slots;

        struct ListenerEntry
        {
            u64 id = 0;
            InventoryCallback callback;
        };
        std::vector<ListenerEntry> m_listeners;
        u64 m_nextListenerId = 1;
    };
}
