// Copyright Neofilisoft. All Rights Reserved.
#include "ui/widgets/UIInputField.h"

#include "ui/render/UIFont.h"
#include "ui/render/UIRenderer.h"
#include "ui/style/UITheme.h"

#include <SDL3/SDL_keycode.h>

#include <algorithm>

namespace lacrima::ui
{
    UIInputField::UIInputField(std::string name)
        : UINode(std::move(name))
    {
        m_focusMode = UIFocusMode::All;
    }

    void UIInputField::SetText(std::string text)
    {
        if (text.size() > m_maxLength)
        {
            text.resize(m_maxLength);
        }
        m_text = std::move(text);
        m_cursorPos = m_text.size();
    }

    void UIInputField::OnKeyDown(UIKeyEvent& e)
    {
        if (!m_enabled || !m_focused) return;

        bool modified = false;
        if (e.keyCode == SDLK_BACKSPACE && m_cursorPos > 0)
        {
            m_text.erase(m_cursorPos - 1, 1);
            --m_cursorPos;
            modified = true;
            e.handled = true;
        }
        else if (e.keyCode == SDLK_DELETE && m_cursorPos < m_text.size())
        {
            m_text.erase(m_cursorPos, 1);
            modified = true;
            e.handled = true;
        }
        else if (e.keyCode == SDLK_LEFT && m_cursorPos > 0)
        {
            --m_cursorPos;
            e.handled = true;
        }
        else if (e.keyCode == SDLK_RIGHT && m_cursorPos < m_text.size())
        {
            ++m_cursorPos;
            e.handled = true;
        }
        else if (e.keyCode == SDLK_HOME)
        {
            m_cursorPos = 0;
            e.handled = true;
        }
        else if (e.keyCode == SDLK_END)
        {
            m_cursorPos = m_text.size();
            e.handled = true;
        }
        else if (e.keyCode == SDLK_RETURN)
        {
            if (m_onSubmit) m_onSubmit(m_text);
            e.handled = true;
        }

        if (modified)
        {
            if (m_onTextChanged) m_onTextChanged(m_text);
            UIValueChangedEvent valEvt{};
            valEvt.type = UIEventType::ValueChanged;
            valEvt.newValue = m_text;
            m_eventDispatcher.Dispatch(valEvt);
        }

        UINode::OnKeyDown(e);
    }

    void UIInputField::OnTextInput(UITextInputEvent& e)
    {
        if (!m_enabled || !m_focused || e.text.empty()) return;

        const usize remaining = m_maxLength > m_text.size() ? (m_maxLength - m_text.size()) : 0;
        if (remaining > 0)
        {
            const std::string toInsert = e.text.substr(0, remaining);
            m_text.insert(m_cursorPos, toInsert);
            m_cursorPos += toInsert.size();
            if (m_onTextChanged) m_onTextChanged(m_text);

            UIValueChangedEvent valEvt{};
            valEvt.type = UIEventType::ValueChanged;
            valEvt.newValue = m_text;
            m_eventDispatcher.Dispatch(valEvt);
        }
        e.handled = true;
        UINode::OnTextInput(e);
    }

    void UIInputField::OnFocusGained()
    {
        m_cursorPos = std::min(m_cursorPos, m_text.size());
        UINode::OnFocusGained();
    }

    void UIInputField::OnFocusLost()
    {
        UINode::OnFocusLost();
    }

    void UIInputField::OnDraw(UIRenderer& renderer)
    {
        const UIInputFieldStyle& style = m_styleOverride.has_value()
            ? *m_styleOverride
            : UITheme::Get().GetInputFieldStyle(m_styleClass);

        const UIBoxStyle& box = m_focused ? style.focused : style.normal;
        renderer.DrawBorderedRect(m_computedRect, box.backgroundColor, box.borderColor, box.borderWidth, box.cornerRadius);

        const UIRect content = m_computedRect.Shrink(style.padding);
        const UIFont* font = renderer.GetFont(style.text.fontFamily);
        if (!font) return;

        renderer.PushScissor(content);
        const f32 textY = content.y + std::max(0.0f, (content.height - font->GetLineHeight()) * 0.5f);

        if (m_text.empty() && !m_focused)
        {
            renderer.DrawText(m_placeholder, { content.x, textY }, *font, style.placeholder.color);
        }
        else
        {
            renderer.DrawText(m_text, { content.x, textY }, *font, style.text.color);

            if (m_focused)
            {
                const std::string prefix = m_text.substr(0, std::min(m_cursorPos, m_text.size()));
                const f32 cursorOffset = font->MeasureTextWidth(prefix);
                const UIRect caretRect = {
                    content.x + cursorOffset,
                    textY,
                    style.cursorWidth,
                    font->GetLineHeight()
                };
                renderer.DrawRect(caretRect, style.cursorColor);
            }
        }
        renderer.PopScissor();
    }
}
