// Copyright Neofilisoft. All Rights Reserved.
#include "ui/widgets/UIImage.h"

#include "ui/render/UIRenderer.h"
#include "ui/style/UITheme.h"

namespace lacrima::ui
{
    UIImage::UIImage(std::string name)
        : UINode(std::move(name))
    {
    }

    void UIImage::OnDraw(UIRenderer& renderer)
    {
        const UIImageStyle& style = m_styleOverride.has_value()
            ? *m_styleOverride
            : UITheme::Get().GetImageStyle(m_styleClass);

        if (m_texture != VK_NULL_HANDLE)
        {
            renderer.DrawImageUV(m_computedRect, m_texture, m_u0, m_v0, m_u1, m_v1, style.tint);
        }
        else
        {
            renderer.DrawRoundedRect(m_computedRect, style.tint, style.cornerRadius);
        }
    }
}
