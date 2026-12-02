// Copyright Neofilisoft. All Rights Reserved.
#include "ui/core/UICanvas.h"

#include "ui/render/UIRenderer.h"

#include <SDL3/SDL_keycode.h>

#include <algorithm>

namespace lacrima::ui
{
    UICanvas::UICanvas()
        : m_root(std::make_unique<UINode>("CanvasRoot"))
    {
        m_root->Layout().anchor = UIAnchor::StretchAll();
    }

    void UICanvas::SetViewportSize(u32 pixelWidth, u32 pixelHeight, f32 dpiScale)
    {
        m_pixelWidth  = std::max<u32>(1, pixelWidth);
        m_pixelHeight = std::max<u32>(1, pixelHeight);
        m_dpiScale    = std::max(0.25f, dpiScale);
    }

    void UICanvas::UpdateLayout()
    {
        if (!m_root) return;
        const UIRect rootBounds = {
            0.0f,
            0.0f,
            static_cast<f32>(m_pixelWidth) / m_dpiScale,
            static_cast<f32>(m_pixelHeight) / m_dpiScale
        };
        m_root->ComputeLayout(rootBounds);
    }

    void UICanvas::Draw(UIRenderer& renderer)
    {
        if (!m_root) return;
        UpdateLayout();
        m_root->DrawTree(renderer);
    }

    void UICanvas::SetFocus(UINode* node)
    {
        if (m_focusedNode == node) return;

        if (m_focusedNode)
        {
            m_focusedNode->OnFocusLost();
        }
        m_focusedNode = node;
        if (m_focusedNode)
        {
            m_focusedNode->OnFocusGained();
        }
    }

    void UICanvas::CollectFocusableNodes(UINode* node, std::vector<UINode*>& out) const
    {
        if (!node || !node->IsVisible() || !node->IsEnabled()) return;
        if (node->GetFocusMode() == UIFocusMode::All)
        {
            out.push_back(node);
        }
        for (usize i = 0; i < node->GetChildCount(); ++i)
        {
            CollectFocusableNodes(node->GetChild(i), out);
        }
    }

    void UICanvas::FocusNext()
    {
        std::vector<UINode*> focusables;
        CollectFocusableNodes(m_root.get(), focusables);
        if (focusables.empty()) return;

        if (!m_focusedNode)
        {
            SetFocus(focusables.front());
            return;
        }
        auto it = std::find(focusables.begin(), focusables.end(), m_focusedNode);
        if (it == focusables.end() || std::next(it) == focusables.end())
        {
            SetFocus(focusables.front());
        }
        else
        {
            SetFocus(*std::next(it));
        }
    }

    void UICanvas::FocusPrevious()
    {
        std::vector<UINode*> focusables;
        CollectFocusableNodes(m_root.get(), focusables);
        if (focusables.empty()) return;

        if (!m_focusedNode)
        {
            SetFocus(focusables.back());
            return;
        }
        auto it = std::find(focusables.begin(), focusables.end(), m_focusedNode);
        if (it == focusables.end() || it == focusables.begin())
        {
            SetFocus(focusables.back());
        }
        else
        {
            SetFocus(*std::prev(it));
        }
    }

    bool UICanvas::ProcessSDLEvent(const SDL_Event& ev)
    {
        if (!m_root) return false;

        switch (ev.type)
        {
            case SDL_EVENT_MOUSE_MOTION:
            {
                const UIVector2 pos = { ev.motion.x / m_dpiScale, ev.motion.y / m_dpiScale };
                UINode* hit = m_root->HitTestTree(pos);
                if (hit == m_root.get()) hit = nullptr;

                if (hit != m_hoveredNode)
                {
                    if (m_hoveredNode)
                    {
                        UIPointerEvent exitEvt{};
                        exitEvt.position = pos;
                        m_hoveredNode->OnPointerExit(exitEvt);
                    }
                    m_hoveredNode = hit;
                    if (m_hoveredNode)
                    {
                        UIPointerEvent enterEvt{};
                        enterEvt.position = pos;
                        m_hoveredNode->OnPointerEnter(enterEvt);
                    }
                }

                if (m_hoveredNode)
                {
                    UIPointerEvent moveEvt{};
                    moveEvt.position = pos;
                    moveEvt.localPosition = pos - m_hoveredNode->GetComputedRect().Min();
                    m_hoveredNode->OnPointerMove(moveEvt);
                    return moveEvt.handled;
                }
                return false;
            }

            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            {
                const UIVector2 pos = { ev.button.x / m_dpiScale, ev.button.y / m_dpiScale };
                UINode* hit = m_root->HitTestTree(pos);
                if (hit == m_root.get()) hit = nullptr;

                if (hit && hit->GetFocusMode() != UIFocusMode::None)
                {
                    SetFocus(hit);
                }
                else
                {
                    SetFocus(nullptr);
                }

                m_pressedNode = hit;
                if (hit)
                {
                    UIPointerEvent downEvt{};
                    downEvt.position = pos;
                    downEvt.localPosition = pos - hit->GetComputedRect().Min();
                    downEvt.button = ev.button.button > 0 ? static_cast<u8>(ev.button.button - 1) : 0;
                    hit->OnPointerDown(downEvt);
                    return true;
                }
                return false;
            }

            case SDL_EVENT_MOUSE_BUTTON_UP:
            {
                const UIVector2 pos = { ev.button.x / m_dpiScale, ev.button.y / m_dpiScale };
                UINode* target = m_pressedNode ? m_pressedNode : m_root->HitTestTree(pos);
                m_pressedNode = nullptr;

                if (target && target != m_root.get())
                {
                    UIPointerEvent upEvt{};
                    upEvt.position = pos;
                    upEvt.localPosition = pos - target->GetComputedRect().Min();
                    upEvt.button = ev.button.button > 0 ? static_cast<u8>(ev.button.button - 1) : 0;
                    target->OnPointerUp(upEvt);
                    return upEvt.handled;
                }
                return false;
            }

            case SDL_EVENT_MOUSE_WHEEL:
            {
                if (m_hoveredNode)
                {
                    UIScrollEvent scrollEvt{};
                    scrollEvt.deltaX = ev.wheel.x;
                    scrollEvt.deltaY = ev.wheel.y;
                    UINode* cur = m_hoveredNode;
                    while (cur)
                    {
                        cur->OnScroll(scrollEvt);
                        if (scrollEvt.handled) return true;
                        cur = cur->GetParent();
                    }
                }
                return false;
            }

            case SDL_EVENT_KEY_DOWN:
            {
                if (ev.key.key == SDLK_TAB)
                {
                    if (ev.key.mod & SDL_KMOD_SHIFT) FocusPrevious();
                    else FocusNext();
                    return true;
                }
                if (m_focusedNode)
                {
                    UIKeyEvent keyEvt{};
                    keyEvt.keyCode   = static_cast<i32>(ev.key.key);
                    keyEvt.modifiers = static_cast<u16>(ev.key.mod);
                    keyEvt.isRepeat  = ev.key.repeat;
                    m_focusedNode->OnKeyDown(keyEvt);
                    return keyEvt.handled;
                }
                return false;
            }

            case SDL_EVENT_KEY_UP:
            {
                if (m_focusedNode)
                {
                    UIKeyEvent keyEvt{};
                    keyEvt.keyCode   = static_cast<i32>(ev.key.key);
                    keyEvt.modifiers = static_cast<u16>(ev.key.mod);
                    m_focusedNode->OnKeyUp(keyEvt);
                    return keyEvt.handled;
                }
                return false;
            }

            case SDL_EVENT_TEXT_INPUT:
            {
                if (m_focusedNode && ev.text.text)
                {
                    UITextInputEvent textEvt{};
                    textEvt.text = ev.text.text;
                    m_focusedNode->OnTextInput(textEvt);
                    return textEvt.handled;
                }
                return false;
            }

            default:
                return false;
        }
    }
}
