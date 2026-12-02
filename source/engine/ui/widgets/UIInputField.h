// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"
#include "ui/style/UIStyle.h"

#include <functional>
#include <optional>
#include <string>

namespace lacrima::ui
{
    class UIInputField : public UINode
    {
    public:
        explicit UIInputField(std::string name = "UIInputField");

        const std::string& GetText() const { return m_text; }
        void SetText(std::string text);

        const std::string& GetPlaceholder() const { return m_placeholder; }
        void SetPlaceholder(std::string placeholder) { m_placeholder = std::move(placeholder); }

        u32 GetMaxLength() const { return m_maxLength; }
        void SetMaxLength(u32 maxLen) { m_maxLength = maxLen; }

        void SetOnTextChanged(std::function<void(const std::string&)> cb) { m_onTextChanged = std::move(cb); }
        void SetOnSubmit(std::function<void(const std::string&)> cb) { m_onSubmit = std::move(cb); }

        void SetStyleOverride(const UIInputFieldStyle& style) { m_styleOverride = style; }
        void ClearStyleOverride() { m_styleOverride.reset(); }

        void OnKeyDown(UIKeyEvent& e) override;
        void OnTextInput(UITextInputEvent& e) override;
        void OnFocusGained() override;
        void OnFocusLost() override;
        void OnDraw(UIRenderer& renderer) override;

    private:
        std::string m_text;
        std::string m_placeholder = "Enter text...";
        usize m_cursorPos = 0;
        u32 m_maxLength   = 256;

        std::function<void(const std::string&)> m_onTextChanged;
        std::function<void(const std::string&)> m_onSubmit;
        std::optional<UIInputFieldStyle> m_styleOverride;
    };
}
