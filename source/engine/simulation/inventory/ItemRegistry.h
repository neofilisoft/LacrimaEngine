// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "simulation/inventory/ItemDefinition.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace lacrima::inventory
{
    class ItemRegistry
    {
    public:
        static ItemRegistry& Get();

        bool RegisterItem(ItemDefinition def);
        bool UnregisterItem(StringID id);
        void Clear();

        // Loads item definitions from an INI data file (`[item.<stringId>]` sections).
        // Unknown keys with `attr.<name>` populate `attributes`; `meta.<name>` populate `metadata`.
        bool LoadFromFile(const std::string& path);

        const ItemDefinition* Find(StringID id) const;
        const ItemDefinition* FindByName(const std::string& stringId) const;
        std::vector<const ItemDefinition*> FindByCategory(const std::string& category) const;
        std::vector<const ItemDefinition*> FindByTag(StringID tag) const;
        usize Count() const { return m_items.size(); }

    private:
        ItemRegistry() = default;

        std::unordered_map<StringID, ItemDefinition> m_items;
    };
}
