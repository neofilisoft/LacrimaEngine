// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"
#include "ui/style/UIStyle.h"

#include <optional>

namespace lacrima::ui
{
    class UIPanel : public UINode
    {
    public:
        explicit UIPanel(std::string name = "UIPanel");

        void SetStyleOverride(const UIBoxStyle& style) { m_styleOverride = style; }
        void ClearStyleOverride() { m_styleOverride.reset(); }

        void OnDraw(UIRenderer& renderer) override;

    private:
        std::optional<UIBoxStyle> m_styleOverride;
    };
}
