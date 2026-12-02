// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"
#include "ui/style/UIStyle.h"

#include <functional>
#include <optional>
#include <string>

namespace lacrima::ui
{
    class UIButton : public UINode
    {
    public:
        explicit UIButton(std::string name = "UIButton", std::string label = "Button");

        const std::string& GetLabel() const { return m_label; }
        void SetLabel(std::string label) { m_label = std::move(label); }

        void SetOnClick(std::function<void()> callback) { m_onClick = std::move(callback); }
        void SetStyleOverride(const UIButtonStyle& style) { m_styleOverride = style; }
        void ClearStyleOverride() { m_styleOverride.reset(); }

        void OnPointerDown(UIPointerEvent& e) override;
        void OnPointerUp(UIPointerEvent& e) override;
        void OnPointerExit(UIPointerEvent& e) override;
        void OnClick(UIPointerEvent& e) override;
        void OnKeyDown(UIKeyEvent& e) override;

        void OnDraw(UIRenderer& renderer) override;

    private:
        std::string m_label;
        bool m_pressed = false;
        std::function<void()> m_onClick;
        std::optional<UIButtonStyle> m_styleOverride;
    };
}
