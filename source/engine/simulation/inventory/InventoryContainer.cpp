// Copyright Neofilisoft. All Rights Reserved.
#include "simulation/inventory/InventoryContainer.h"

#include "core/serialization/Serialization.h"
#include "simulation/inventory/ItemRegistry.h"

#include <algorithm>

namespace lacrima::inventory
{
    InventoryContainer::InventoryContainer(u32 capacity,
                                           InventoryMode mode,
                                           u32 gridWidth,
                                           u32 gridHeight,
                                           f32 maxWeight)
        : m_mode(mode)
        , m_gridWidth(std::max<u32>(1, gridWidth))
        , m_gridHeight(std::max<u32>(1, gridHeight))
        , m_maxWeight(maxWeight)
    {
        if (m_mode == InventoryMode::SlotBased)
        {
            m_slots.resize(std::max<u32>(1, capacity));
        }
    }

    f32 InventoryContainer::GetTotalWeight() const
    {
        f32 total = 0.0f;
        const auto& reg = ItemRegistry::Get();
        for (const auto& stack : m_slots)
        {
            if (stack.IsEmpty()) continue;
            if (const ItemDefinition* def = reg.Find(stack.itemId))
            {
                total += def->weight * static_cast<f32>(stack.count);
            }
        }
        return total;
    }

    bool InventoryContainer::CanFitInGrid(u32 x, u32 y, u32 w, u32 h, std::optional<u32> ignoreSlot) const
    {
        if (x + w > m_gridWidth || y + h > m_gridHeight) return false;

        const auto& reg = ItemRegistry::Get();
        for (u32 i = 0; i < static_cast<u32>(m_slots.size()); ++i)
        {
            if (ignoreSlot.has_value() && i == *ignoreSlot) continue;
            const auto& s = m_slots[i];
            if (s.IsEmpty()) continue;

            u32 sw = 1, sh = 1;
            if (const ItemDefinition* def = reg.Find(s.itemId))
            {
                sw = s.rotated ? def->gridHeight : def->gridWidth;
                sh = s.rotated ? def->gridWidth  : def->gridHeight;
            }

            const bool overlapX = x < (s.gridX + sw) && (x + w) > s.gridX;
            const bool overlapY = y < (s.gridY + sh) && (y + h) > s.gridY;
            if (overlapX && overlapY) return false;
        }
        return true;
    }

    bool InventoryContainer::FindFreeGridCell(u32 w, u32 h, u32& outX, u32& outY) const
    {
        for (u32 y = 0; y + h <= m_gridHeight; ++y)
        {
            for (u32 x = 0; x + w <= m_gridWidth; ++x)
            {
                if (CanFitInGrid(x, y, w, h))
                {
                    outX = x;
                    outY = y;
                    return true;
                }
            }
        }
        return false;
    }

    u32 InventoryContainer::AddItem(StringID itemId, u32 count)
    {
        if (!static_cast<bool>(itemId) || count == 0) return 0;

        const ItemDefinition* def = ItemRegistry::Get().Find(itemId);
        const u32 maxStack   = def ? def->maxStack : 1;
        const f32 unitWeight = def ? def->weight   : 0.0f;
        const u32 gw         = def ? def->gridWidth  : 1;
        const u32 gh         = def ? def->gridHeight : 1;

        u32 allowedCount = count;
        if (m_maxWeight > 0.0f && unitWeight > 0.0f)
        {
            const f32 remainingWeight = std::max(0.0f, m_maxWeight - GetTotalWeight());
            const u32 maxByWeight = static_cast<u32>(remainingWeight / unitWeight);
            allowedCount = std::min(allowedCount, maxByWeight);
            if (allowedCount == 0) return 0;
        }

        u32 remaining = allowedCount;

        // 1. Merge into existing partial stacks first.
        for (u32 i = 0; i < static_cast<u32>(m_slots.size()) && remaining > 0; ++i)
        {
            auto& slot = m_slots[i];
            if (slot.itemId == itemId && slot.count < maxStack)
            {
                const u32 add = std::min(remaining, maxStack - slot.count);
                slot.count += add;
                remaining  -= add;
                Notify({ InventoryChangeEvent::Kind::Added, itemId, add, i });
            }
        }

        // 2. Place remaining into empty slots or grid cells.
        if (m_mode == InventoryMode::SlotBased)
        {
            for (u32 i = 0; i < static_cast<u32>(m_slots.size()) && remaining > 0; ++i)
            {
                auto& slot = m_slots[i];
                if (slot.IsEmpty())
                {
                    const u32 add = std::min(remaining, maxStack);
                    slot.itemId = itemId;
                    slot.count  = add;
                    remaining  -= add;
                    Notify({ InventoryChangeEvent::Kind::Added, itemId, add, i });
                }
            }
        }
        else
        {
            while (remaining > 0)
            {
                u32 gx = 0, gy = 0;
                bool rotated = false;
                if (!FindFreeGridCell(gw, gh, gx, gy))
                {
                    if (gw == gh || !FindFreeGridCell(gh, gw, gx, gy))
                    {
                        break;
                    }
                    rotated = true;
                }

                const u32 add = std::min(remaining, maxStack);
                ItemStack stack{};
                stack.itemId  = itemId;
                stack.count   = add;
                stack.gridX   = gx;
                stack.gridY   = gy;
                stack.rotated = rotated;
                m_slots.push_back(std::move(stack));
                remaining -= add;
                Notify({ InventoryChangeEvent::Kind::Added, itemId, add, static_cast<u32>(m_slots.size() - 1) });
            }
        }

        return allowedCount - remaining;
    }

    u32 InventoryContainer::RemoveItem(StringID itemId, u32 count)
    {
        if (!static_cast<bool>(itemId) || count == 0) return 0;

        u32 remaining = count;
        for (u32 i = 0; i < static_cast<u32>(m_slots.size()) && remaining > 0; ++i)
        {
            if (m_slots[i].itemId == itemId && m_slots[i].count > 0)
            {
                const u32 take = std::min(remaining, m_slots[i].count);
                m_slots[i].count -= take;
                remaining -= take;
                if (m_slots[i].count == 0)
                {
                    m_slots[i] = ItemStack{};
                }
                Notify({ InventoryChangeEvent::Kind::Removed, itemId, take, i });
            }
        }

        if (m_mode == InventoryMode::GridBased)
        {
            m_slots.erase(std::remove_if(m_slots.begin(), m_slots.end(),
                          [](const ItemStack& s) { return s.IsEmpty(); }),
                          m_slots.end());
        }

        return count - remaining;
    }

    u32 InventoryContainer::RemoveFromSlot(u32 slotIndex, u32 count)
    {
        if (slotIndex >= m_slots.size() || m_slots[slotIndex].IsEmpty() || count == 0) return 0;

        const StringID id = m_slots[slotIndex].itemId;
        const u32 take = std::min(count, m_slots[slotIndex].count);
        m_slots[slotIndex].count -= take;
        if (m_slots[slotIndex].count == 0)
        {
            if (m_mode == InventoryMode::GridBased)
            {
                m_slots.erase(m_slots.begin() + static_cast<isize>(slotIndex));
            }
            else
            {
                m_slots[slotIndex] = ItemStack{};
            }
        }
        Notify({ InventoryChangeEvent::Kind::Removed, id, take, slotIndex });
        return take;
    }

    bool InventoryContainer::SwapSlots(u32 slotA, u32 slotB)
    {
        if (m_mode != InventoryMode::SlotBased) return false;
        if (slotA >= m_slots.size() || slotB >= m_slots.size() || slotA == slotB) return false;

        // Merge if identical item and target has room.
        if (!m_slots[slotA].IsEmpty() && m_slots[slotA].itemId == m_slots[slotB].itemId)
        {
            const ItemDefinition* def = ItemRegistry::Get().Find(m_slots[slotA].itemId);
            const u32 maxStack = def ? def->maxStack : 1;
            const u32 space = maxStack > m_slots[slotB].count ? (maxStack - m_slots[slotB].count) : 0;
            if (space > 0)
            {
                const u32 move = std::min(space, m_slots[slotA].count);
                m_slots[slotB].count += move;
                m_slots[slotA].count -= move;
                if (m_slots[slotA].count == 0) m_slots[slotA] = ItemStack{};
                Notify({ InventoryChangeEvent::Kind::Moved, m_slots[slotB].itemId, move, slotB });
                return true;
            }
        }

        std::swap(m_slots[slotA], m_slots[slotB]);
        Notify({ InventoryChangeEvent::Kind::Swapped, m_slots[slotA].itemId, m_slots[slotA].count, slotA });
        return true;
    }

    bool InventoryContainer::SplitStack(u32 sourceSlot, u32 splitCount, u32 targetSlot)
    {
        if (m_mode != InventoryMode::SlotBased) return false;
        if (sourceSlot >= m_slots.size() || targetSlot >= m_slots.size() || sourceSlot == targetSlot) return false;

        auto& src = m_slots[sourceSlot];
        auto& dst = m_slots[targetSlot];
        if (src.IsEmpty() || splitCount == 0 || splitCount >= src.count) return false;
        if (!dst.IsEmpty()) return false;

        dst = src;
        dst.count = splitCount;
        src.count -= splitCount;
        Notify({ InventoryChangeEvent::Kind::Moved, dst.itemId, splitCount, targetSlot });
        return true;
    }

    bool InventoryContainer::MoveToGrid(u32 slotIndex, u32 targetX, u32 targetY, bool rotated)
    {
        if (m_mode != InventoryMode::GridBased || slotIndex >= m_slots.size()) return false;

        auto& stack = m_slots[slotIndex];
        const ItemDefinition* def = ItemRegistry::Get().Find(stack.itemId);
        const u32 gw = def ? (rotated ? def->gridHeight : def->gridWidth)  : 1;
        const u32 gh = def ? (rotated ? def->gridWidth  : def->gridHeight) : 1;

        if (!CanFitInGrid(targetX, targetY, gw, gh, slotIndex)) return false;

        stack.gridX   = targetX;
        stack.gridY   = targetY;
        stack.rotated = rotated;
        Notify({ InventoryChangeEvent::Kind::Moved, stack.itemId, stack.count, slotIndex });
        return true;
    }

    void InventoryContainer::Sort(InventorySortMode sortMode)
    {
        const auto& reg = ItemRegistry::Get();

        std::sort(m_slots.begin(), m_slots.end(), [&](const ItemStack& a, const ItemStack& b) {
            if (a.IsEmpty() != b.IsEmpty()) return !a.IsEmpty();
            if (a.IsEmpty()) return false;

            const ItemDefinition* da = reg.Find(a.itemId);
            const ItemDefinition* db = reg.Find(b.itemId);

            switch (sortMode)
            {
                case InventorySortMode::ByName:
                {
                    const std::string na = da ? da->displayName : "";
                    const std::string nb = db ? db->displayName : "";
                    return na < nb;
                }
                case InventorySortMode::ByCategory:
                {
                    const std::string ca = da ? da->category : "";
                    const std::string cb = db ? db->category : "";
                    if (ca != cb) return ca < cb;
                    return (da ? da->displayName : "") < (db ? db->displayName : "");
                }
                case InventorySortMode::ByWeightDesc:
                {
                    const f32 wa = (da ? da->weight : 0.0f) * static_cast<f32>(a.count);
                    const f32 wb = (db ? db->weight : 0.0f) * static_cast<f32>(b.count);
                    return wa > wb;
                }
                case InventorySortMode::ByCountDesc:
                    return a.count > b.count;
            }
            return false;
        });

        Notify({ InventoryChangeEvent::Kind::Sorted, {}, 0, 0 });
    }

    void InventoryContainer::Clear()
    {
        if (m_mode == InventoryMode::GridBased)
        {
            m_slots.clear();
        }
        else
        {
            for (auto& s : m_slots) s = ItemStack{};
        }
        Notify({ InventoryChangeEvent::Kind::Cleared, {}, 0, 0 });
    }

    u32 InventoryContainer::GetItemCount(StringID itemId) const
    {
        u32 total = 0;
        for (const auto& s : m_slots)
        {
            if (s.itemId == itemId) total += s.count;
        }
        return total;
    }

    bool InventoryContainer::HasItem(StringID itemId, u32 minCount) const
    {
        return GetItemCount(itemId) >= minCount;
    }

    std::vector<u32> InventoryContainer::FindSlotsByTag(StringID tag) const
    {
        std::vector<u32> result;
        const auto& reg = ItemRegistry::Get();
        for (u32 i = 0; i < static_cast<u32>(m_slots.size()); ++i)
        {
            if (m_slots[i].IsEmpty()) continue;
            if (const ItemDefinition* def = reg.Find(m_slots[i].itemId))
            {
                if (def->HasTag(tag)) result.push_back(i);
            }
        }
        return result;
    }

    const ItemStack* InventoryContainer::GetSlot(u32 slotIndex) const
    {
        return slotIndex < m_slots.size() ? &m_slots[slotIndex] : nullptr;
    }

    u64 InventoryContainer::AddListener(InventoryCallback cb)
    {
        const u64 id = m_nextListenerId++;
        m_listeners.push_back({ id, std::move(cb) });
        return id;
    }

    void InventoryContainer::RemoveListener(u64 listenerId)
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

    void InventoryContainer::Notify(const InventoryChangeEvent& evt) const
    {
        const auto copy = m_listeners;
        for (const auto& entry : copy)
        {
            if (entry.callback) entry.callback(evt);
        }
    }

    void InventoryContainer::Save(BinaryWriter& writer) const
    {
        writer.WritePrimitive<u8>(static_cast<u8>(m_mode));
        writer.WritePrimitive<u32>(m_gridWidth);
        writer.WritePrimitive<u32>(m_gridHeight);
        writer.WritePrimitive<f32>(m_maxWeight);
        writer.WritePrimitive<u32>(static_cast<u32>(m_slots.size()));

        for (const auto& s : m_slots)
        {
            writer.WritePrimitive<u64>(s.itemId.Value());
            writer.WritePrimitive<u32>(s.count);
            writer.WritePrimitive<u32>(s.gridX);
            writer.WritePrimitive<u32>(s.gridY);
            writer.WritePrimitive<u8>(s.rotated ? 1 : 0);
            writer.WritePrimitive<u32>(static_cast<u32>(s.instanceAttributes.size()));
            for (const auto& [k, v] : s.instanceAttributes)
            {
                writer.WriteString(k);
                writer.WritePrimitive<f64>(v);
            }
        }
    }

    bool InventoryContainer::Load(BinaryReader& reader)
    {
        m_mode = static_cast<InventoryMode>(reader.ReadPrimitive<u8>());
        m_gridWidth  = reader.ReadPrimitive<u32>();
        m_gridHeight = reader.ReadPrimitive<u32>();
        m_maxWeight  = reader.ReadPrimitive<f32>();

        const u32 slotCount = reader.ReadPrimitive<u32>();
        if (reader.HasError()) return false;

        m_slots.clear();
        m_slots.resize(slotCount);
        for (u32 i = 0; i < slotCount; ++i)
        {
            m_slots[i].itemId  = StringID(reader.ReadPrimitive<u64>());
            m_slots[i].count   = reader.ReadPrimitive<u32>();
            m_slots[i].gridX   = reader.ReadPrimitive<u32>();
            m_slots[i].gridY   = reader.ReadPrimitive<u32>();
            m_slots[i].rotated = reader.ReadPrimitive<u8>() != 0;

            const u32 attrCount = reader.ReadPrimitive<u32>();
            if (reader.HasError()) return false;

            for (u32 a = 0; a < attrCount; ++a)
            {
                std::string k = reader.ReadString();
                const f64 v = reader.ReadPrimitive<f64>();
                if (reader.HasError()) return false;
                m_slots[i].instanceAttributes[std::move(k)] = v;
            }
        }
        return !reader.HasError();
    }
}
