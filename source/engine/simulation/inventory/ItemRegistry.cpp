// Copyright Neofilisoft. All Rights Reserved.
#include "simulation/inventory/ItemRegistry.h"

#include "core/config/Config.h"
#include "core/logging/Logger.h"

#include <algorithm>
#include <sstream>

namespace lacrima::inventory
{
    namespace
    {
        std::string VariantToString(const ConfigValue& v)
        {
            if (const auto* s = std::get_if<std::string>(&v)) return *s;
            if (const auto* i = std::get_if<i64>(&v)) return std::to_string(*i);
            if (const auto* d = std::get_if<f64>(&v)) return std::to_string(*d);
            if (const auto* b = std::get_if<bool>(&v)) return *b ? "true" : "false";
            return "";
        }

        f64 VariantToFloat(const ConfigValue& v, f64 fallback)
        {
            if (const auto* d = std::get_if<f64>(&v)) return *d;
            if (const auto* i = std::get_if<i64>(&v)) return static_cast<f64>(*i);
            if (const auto* b = std::get_if<bool>(&v)) return *b ? 1.0 : 0.0;
            return fallback;
        }
    }

    ItemRegistry& ItemRegistry::Get()
    {
        static ItemRegistry instance;
        return instance;
    }

    bool ItemRegistry::RegisterItem(ItemDefinition def)
    {
        if (def.stringId.empty() && !static_cast<bool>(def.id))
        {
            return false;
        }
        if (!static_cast<bool>(def.id))
        {
            def.id = StringID(def.stringId);
        }
        def.maxStack   = std::max<u32>(1, def.maxStack);
        def.gridWidth  = std::max<u32>(1, def.gridWidth);
        def.gridHeight = std::max<u32>(1, def.gridHeight);
        m_items[def.id] = std::move(def);
        return true;
    }

    bool ItemRegistry::UnregisterItem(StringID id)
    {
        return m_items.erase(id) > 0;
    }

    void ItemRegistry::Clear()
    {
        m_items.clear();
    }

    bool ItemRegistry::LoadFromFile(const std::string& path)
    {
        ConfigLayer layer;
        if (!layer.LoadFromFile(path))
        {
            LACRIMA_LOG_ERROR(LogCategory::Simulation, "ItemRegistry: failed to load {}", path);
            return false;
        }

        u32 loadedCount = 0;
        for (const std::string& section : layer.GetSectionNames())
        {
            if (section.rfind("item.", 0) != 0) continue;

            ItemDefinition def{};
            def.stringId    = section.substr(5);
            def.id          = StringID(def.stringId);
            def.displayName = def.stringId;

            for (const std::string& key : layer.GetKeysInSection(section))
            {
                const ConfigValue* val = layer.Find(section, key);
                if (!val) continue;

                if (key == "name")             def.displayName = VariantToString(*val);
                else if (key == "description") def.description = VariantToString(*val);
                else if (key == "category")    def.category    = VariantToString(*val);
                else if (key == "icon")        def.iconAsset   = VariantToString(*val);
                else if (key == "max_stack")   def.maxStack    = static_cast<u32>(std::max<f64>(1.0, VariantToFloat(*val, 1.0)));
                else if (key == "weight")      def.weight      = static_cast<f32>(std::max<f64>(0.0, VariantToFloat(*val, 0.0)));
                else if (key == "grid_width")  def.gridWidth   = static_cast<u32>(std::max<f64>(1.0, VariantToFloat(*val, 1.0)));
                else if (key == "grid_height") def.gridHeight  = static_cast<u32>(std::max<f64>(1.0, VariantToFloat(*val, 1.0)));
                else if (key == "tags")
                {
                    std::stringstream ss(VariantToString(*val));
                    std::string token;
                    while (std::getline(ss, token, ','))
                    {
                        const usize first = token.find_first_not_of(" \t");
                        const usize last  = token.find_last_not_of(" \t");
                        if (first != std::string::npos)
                        {
                            def.tags.emplace_back(token.substr(first, last - first + 1));
                        }
                    }
                }
                else if (key.rfind("attr.", 0) == 0)
                {
                    def.attributes[key.substr(5)] = VariantToFloat(*val, 0.0);
                }
                else if (key.rfind("meta.", 0) == 0)
                {
                    def.metadata[key.substr(5)] = VariantToString(*val);
                }
            }

            if (RegisterItem(std::move(def)))
            {
                ++loadedCount;
            }
        }

        LACRIMA_LOG_INFO(LogCategory::Simulation, "ItemRegistry: loaded {} items from {}", loadedCount, path);
        return true;
    }

    const ItemDefinition* ItemRegistry::Find(StringID id) const
    {
        auto it = m_items.find(id);
        return it != m_items.end() ? &it->second : nullptr;
    }

    const ItemDefinition* ItemRegistry::FindByName(const std::string& stringId) const
    {
        return Find(StringID(stringId));
    }

    std::vector<const ItemDefinition*> ItemRegistry::FindByCategory(const std::string& category) const
    {
        std::vector<const ItemDefinition*> out;
        for (const auto& [id, def] : m_items)
        {
            if (def.category == category) out.push_back(&def);
        }
        return out;
    }

    std::vector<const ItemDefinition*> ItemRegistry::FindByTag(StringID tag) const
    {
        std::vector<const ItemDefinition*> out;
        for (const auto& [id, def] : m_items)
        {
            if (def.HasTag(tag)) out.push_back(&def);
        }
        return out;
    }
}
