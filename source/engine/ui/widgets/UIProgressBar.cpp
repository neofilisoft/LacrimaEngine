// Copyright Neofilisoft. All Rights Reserved.
#include "ui/widgets/UIProgressBar.h"

#include "ui/render/UIFont.h"
#include "ui/render/UIRenderer.h"
#include "ui/style/UITheme.h"

#include <algorithm>
#include <cstdio>

namespace lacrima::ui
{
    UIProgressBar::UIProgressBar(std::string name)
        : UINode(std::move(name))
    {
    }

    void UIProgressBar::SetValue(f32 value)
    {
        m_value = std::clamp(value, m_minValue, m_maxValue);
    }

    void UIProgressBar::SetRange(f32 minVal, f32 maxVal)
    {
        m_minValue = minVal;
        m_maxValue = std::max(minVal + 0.0001f, maxVal);
        m_value    = std::clamp(m_value, m_minValue, m_maxValue);
    }

    f32 UIProgressBar::GetNormalized() const
    {
        return std::clamp((m_value - m_minValue) / (m_maxValue - m_minValue), 0.0f, 1.0f);
    }

    void UIProgressBar::OnDraw(UIRenderer& renderer)
    {
        const UIProgressBarStyle& style = m_styleOverride.has_value()
            ? *m_styleOverride
            : UITheme::Get().GetProgressBarStyle(m_styleClass);

        renderer.DrawBorderedRect(m_computedRect,
                                  style.background.backgroundColor,
                                  style.background.borderColor,
                                  style.background.borderWidth,
                                  style.cornerRadius);

        const f32 norm = GetNormalized();
        if (norm > 0.0f)
        {
            const f32 pad = style.background.borderWidth + 1.0f;
            const UIRect fillRect = {
                m_computedRect.x + pad,
                m_computedRect.y + pad,
                std::max(0.0f, (m_computedRect.width - pad * 2.0f) * norm),
                std::max(0.0f, m_computedRect.height - pad * 2.0f)
            };
            const UIColor fillCol = style.ResolveFillColor(norm);
            renderer.DrawRoundedRect(fillRect, fillCol, std::max(0.0f, style.cornerRadius - 1.0f));
        }

        if (m_showLabel)
        {
            if (const UIFont* font = renderer.GetDefaultFont())
            {
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%.0f%%", norm * 100.0f);
                renderer.DrawTextCentered(buf, m_computedRect, *font, UIColor::White());
            }
        }
    }
}
