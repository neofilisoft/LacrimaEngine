// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"
#include "ui/style/UIStyle.h"

#include <optional>
#include <string>

namespace lacrima::ui
{
    class UIText : public UINode
    {
    public:
        explicit UIText(std::string name = "UIText", std::string text = "");

        const std::string& GetText() const { return m_text; }
        void SetText(std::string text) { m_text = std::move(text); }

        void SetStyleOverride(const UITextStyle& style) { m_styleOverride = style; }
        void ClearStyleOverride() { m_styleOverride.reset(); }

        void SetWordWrap(bool wrap) { m_wordWrap = wrap; }
        bool GetWordWrap() const { return m_wordWrap; }

        UIVector2 MeasureDesiredSize() const override;
        void OnDraw(UIRenderer& renderer) override;

    private:
        std::string m_text;
        std::optional<UITextStyle> m_styleOverride;
        bool m_wordWrap = false;
    };
}
