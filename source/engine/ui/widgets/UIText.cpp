// Copyright Neofilisoft. All Rights Reserved.
#include "ui/widgets/UIText.h"

#include "ui/render/UIFont.h"
#include "ui/render/UIRenderer.h"
#include "ui/style/UITheme.h"

namespace lacrima::ui
{
    UIText::UIText(std::string name, std::string text)
        : UINode(std::move(name))
        , m_text(std::move(text))
    {
    }

    UIVector2 UIText::MeasureDesiredSize() const
    {
        const UITextStyle& style = m_styleOverride.has_value()
            ? *m_styleOverride
            : UITheme::Get().GetTextStyle(m_styleClass);

        const f32 approxCharWidth = style.fontSize * 0.55f;
        return {
            static_cast<f32>(m_text.size()) * approxCharWidth + m_padding.Horizontal(),
            style.fontSize * 1.25f + m_padding.Vertical()
        };
    }

    void UIText::OnDraw(UIRenderer& renderer)
    {
        if (m_text.empty()) return;

        const UITextStyle& style = m_styleOverride.has_value()
            ? *m_styleOverride
            : UITheme::Get().GetTextStyle(m_styleClass);

        const UIFont* font = renderer.GetFont(style.fontFamily);
        if (!font) return;

        const UIRect content = GetContentRect();
        const f32 maxWidth = m_wordWrap ? content.width : 0.0f;

        if (style.alignment == UIHorizontalAlignment::Center)
        {
            renderer.DrawTextCentered(m_text, content, *font, style.color);
        }
        else if (style.alignment == UIHorizontalAlignment::Right)
        {
            const UIVector2 measured = font->MeasureText(m_text, maxWidth);
            const UIVector2 pos = {
                content.x + std::max(0.0f, content.width - measured.x),
                content.y
            };
            renderer.DrawText(m_text, pos, *font, style.color, maxWidth);
        }
        else
        {
            renderer.DrawText(m_text, content.Min(), *font, style.color, maxWidth);
        }
    }
}
