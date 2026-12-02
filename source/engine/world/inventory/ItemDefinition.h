// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "core/string/StringID.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace lacrima::inventory
{
    // Data-driven item schema. Games define their own items via data files or
    // runtime registration without modifying engine source code.
    struct ItemDefinition
    {
        StringID id;
        std::string stringId;
        std::string displayName;
        std::string description;
        std::string category;
        std::string iconAsset;

        u32 maxStack   = 1;
        f32 weight     = 0.0f;
        u32 gridWidth  = 1;
        u32 gridHeight = 1;

        std::vector<StringID> tags;
        std::unordered_map<std::string, f64> attributes;
        std::unordered_map<std::string, std::string> metadata;

        bool HasTag(StringID tag) const
        {
            for (const auto& t : tags)
            {
                if (t == tag) return true;
            }
            return false;
        }

        f64 GetAttribute(const std::string& key, f64 defaultVal = 0.0) const
        {
            auto it = attributes.find(key);
            return it != attributes.end() ? it->second : defaultVal;
        }

        std::string GetMetadata(const std::string& key, const std::string& defaultVal = "") const
        {
            auto it = metadata.find(key);
            return it != metadata.end() ? it->second : defaultVal;
        }
    };

    struct ItemStack
    {
        StringID itemId;
        u32 count      = 0;
        u32 gridX      = 0;
        u32 gridY      = 0;
        bool rotated   = false;
        std::unordered_map<std::string, f64> instanceAttributes;

        bool IsEmpty() const { return !static_cast<bool>(itemId) || count == 0; }
    };
}
