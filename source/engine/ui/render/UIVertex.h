// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"

#include <vulkan/vulkan.h>

#include <array>
#include <cstddef>

namespace lacrima::ui
{
    struct UIVertex
    {
        f32 position[2];   // Screen-space pixel coordinates
        f32 texCoord[2];   // UV for texture/font atlas
        f32 color[4];      // RGBA color
        f32 rectInfo[4];   // [localPosX, localPosY, halfWidth, halfHeight] for SDF rounded rect
        f32 sdfParams[2];  // [cornerRadius, borderWidth]

        static VkVertexInputBindingDescription GetBindingDescription()
        {
            VkVertexInputBindingDescription binding{};
            binding.binding   = 0;
            binding.stride    = sizeof(UIVertex);
            binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
            return binding;
        }

        static std::array<VkVertexInputAttributeDescription, 5> GetAttributeDescriptions()
        {
            std::array<VkVertexInputAttributeDescription, 5> attrs{};

            attrs[0].binding  = 0;
            attrs[0].location = 0;
            attrs[0].format   = VK_FORMAT_R32G32_SFLOAT;
            attrs[0].offset   = offsetof(UIVertex, position);

            attrs[1].binding  = 0;
            attrs[1].location = 1;
            attrs[1].format   = VK_FORMAT_R32G32_SFLOAT;
            attrs[1].offset   = offsetof(UIVertex, texCoord);

            attrs[2].binding  = 0;
            attrs[2].location = 2;
            attrs[2].format   = VK_FORMAT_R32G32B32A32_SFLOAT;
            attrs[2].offset   = offsetof(UIVertex, color);

            attrs[3].binding  = 0;
            attrs[3].location = 3;
            attrs[3].format   = VK_FORMAT_R32G32B32A32_SFLOAT;
            attrs[3].offset   = offsetof(UIVertex, rectInfo);

            attrs[4].binding  = 0;
            attrs[4].location = 4;
            attrs[4].format   = VK_FORMAT_R32G32_SFLOAT;
            attrs[4].offset   = offsetof(UIVertex, sdfParams);

            return attrs;
        }
    };
}
