// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"
#include "ui/style/UIStyle.h"

#include <vulkan/vulkan.h>
#include <optional>

namespace lacrima::ui
{
    class UIImage : public UINode
    {
    public:
        explicit UIImage(std::string name = "UIImage");

        void SetTexture(VkDescriptorSet texture) { m_texture = texture; }
        VkDescriptorSet GetTexture() const { return m_texture; }

        void SetUVRect(f32 u0, f32 v0, f32 u1, f32 v1)
        {
            m_u0 = u0; m_v0 = v0; m_u1 = u1; m_v1 = v1;
        }

        void SetStyleOverride(const UIImageStyle& style) { m_styleOverride = style; }
        void ClearStyleOverride() { m_styleOverride.reset(); }

        void OnDraw(UIRenderer& renderer) override;

    private:
        VkDescriptorSet m_texture = VK_NULL_HANDLE;
        f32 m_u0 = 0.0f, m_v0 = 0.0f, m_u1 = 1.0f, m_v1 = 1.0f;
        std::optional<UIImageStyle> m_styleOverride;
    };
}
