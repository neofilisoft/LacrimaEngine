// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"
#include "ui/style/UIStyle.h"

#include <optional>
#include <string>

namespace lacrima::ui
{
    class UIProgressBar : public UINode
    {
    public:
        explicit UIProgressBar(std::string name = "UIProgressBar");

        f32 GetValue() const { return m_value; }
        void SetValue(f32 value);

        f32 GetMinValue() const { return m_minValue; }
        f32 GetMaxValue() const { return m_maxValue; }
        void SetRange(f32 minVal, f32 maxVal);

        f32 GetNormalized() const;

        bool GetShowLabel() const { return m_showLabel; }
        void SetShowLabel(bool show) { m_showLabel = show; }

        void SetStyleOverride(const UIProgressBarStyle& style) { m_styleOverride = style; }
        void ClearStyleOverride() { m_styleOverride.reset(); }

        void OnDraw(UIRenderer& renderer) override;

    private:
        f32 m_value    = 1.0f;
        f32 m_minValue = 0.0f;
        f32 m_maxValue = 1.0f;
        bool m_showLabel = false;
        std::optional<UIProgressBarStyle> m_styleOverride;
    };
}
