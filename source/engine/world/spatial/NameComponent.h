// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "core/reflection/Reflection.h"
#include <algorithm>
#include <cstring>
#include <string_view>

namespace lacrima::sim
{
    struct NameComponent
    {
        char name[64] = "Entity";

        void SetName(std::string_view sv)
        {
            const usize len = std::min(sv.size(), sizeof(name) - 1);
            if (len > 0)
            {
                std::memcpy(name, sv.data(), len);
            }
            name[len] = '\0';
        }

        const char* GetName() const
        {
            return name;
        }
    };
}
