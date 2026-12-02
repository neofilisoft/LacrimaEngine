// Copyright Neofilisoft. All Rights Reserved.
#include "ui/widgets/UIButton.h"

#include "ui/render/UIFont.h"
#include "ui/render/UIRenderer.h"
#include "ui/style/UITheme.h"

#include <SDL3/SDL_keycode.h>

namespace lacrima::ui
{
    UIButton::UIButton(std::string name, std::string label)
        : UINode(std::move(name))
        , m_label(std::move(label))
    {
        m_focusMode = UIFocusMode::All;
    }

    void UIButton::OnPointerDown(UIPointerEvent& e)
    {
        if (m_enabled && e.button == 0)
        {
            m_pressed = true;
            e.handled = true;
        }
        UINode::OnPointerDown(e);
    }

    void UIButton::OnPointerUp(UIPointerEvent& e)
    {
        if (m_pressed && e.button == 0)
        {
            m_pressed = false;
            if (m_enabled && HitTest(e.position))
            {
                OnClick(e);
            }
            e.handled = true;
        }
        UINode::OnPointerUp(e);
    }

    void UIButton::OnPointerExit(UIPointerEvent& e)
    {
        m_pressed = false;
        UINode::OnPointerExit(e);
    }

    void UIButton::OnClick(UIPointerEvent& e)
    {
        if (m_enabled && m_onClick)
        {
            m_onClick();
        }
        e.handled = true;
        UINode::OnClick(e);
    }

    void UIButton::OnKeyDown(UIKeyEvent& e)
    {
        if (m_enabled && (e.keyCode == SDLK_RETURN || e.keyCode == SDLK_SPACE))
        {
            UIPointerEvent synthetic{};
            synthetic.position = m_computedRect.Center();
            OnClick(synthetic);
            e.handled = true;
        }
        UINode::OnKeyDown(e);
    }

    void UIButton::OnDraw(UIRenderer& renderer)
    {
        const UIButtonStyle& style = m_styleOverride.has_value()
            ? *m_styleOverride
            : UITheme::Get().GetButtonStyle(m_styleClass);

        const UIBoxStyle& box   = style.ResolveBox(m_hovered || m_focused, m_pressed, m_enabled);
        const UITextStyle& txt  = style.ResolveText(m_hovered || m_focused, m_pressed, m_enabled);

        renderer.DrawBorderedRect(m_computedRect, box.backgroundColor, box.borderColor, box.borderWidth, box.cornerRadius);

        if (!m_label.empty())
        {
            if (const UIFont* font = renderer.GetFont(txt.fontFamily))
            {
                renderer.DrawTextCentered(m_label, m_computedRect.Shrink(style.padding), *font, txt.color);
            }
        }
    }
}
