// Copyright Neofilisoft. All Rights Reserved.
#include "ui/widgets/UIPanel.h"

#include "ui/render/UIRenderer.h"
#include "ui/style/UITheme.h"

namespace lacrima::ui
{
    UIPanel::UIPanel(std::string name)
        : UINode(std::move(name))
    {
    }

    void UIPanel::OnDraw(UIRenderer& renderer)
    {
        const UIBoxStyle& style = m_styleOverride.has_value()
            ? *m_styleOverride
            : UITheme::Get().GetBoxStyle(m_styleClass);

        renderer.DrawBorderedRect(m_computedRect,
                                  style.backgroundColor,
                                  style.borderColor,
                                  style.borderWidth,
                                  style.cornerRadius);
    }
}
