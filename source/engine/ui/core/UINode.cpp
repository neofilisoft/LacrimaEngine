// Copyright Neofilisoft. All Rights Reserved.
#include "ui/core/UINode.h"

#include <atomic>

namespace lacrima::ui
{
    namespace
    {
        std::atomic<u64> g_nextNodeId{ 1 };
    }

    UINode::UINode(std::string name)
        : m_name(std::move(name))
        , m_id(g_nextNodeId.fetch_add(1, std::memory_order_relaxed))
    {
    }

    UINode::~UINode()
    {
        RemoveAllChildren();
    }

    UINode* UINode::AddChild(std::unique_ptr<UINode> child)
    {
        if (!child) return nullptr;
        child->m_parent = this;
        UINode* raw = child.get();
        m_children.push_back(std::move(child));
        return raw;
    }

    bool UINode::RemoveChild(UINode* child)
    {
        if (!child) return false;
        for (usize i = 0; i < m_children.size(); ++i)
        {
            if (m_children[i].get() == child)
            {
                m_children[i]->m_parent = nullptr;
                m_children.erase(m_children.begin() + static_cast<isize>(i));
                return true;
            }
        }
        return false;
    }

    void UINode::RemoveAllChildren()
    {
        for (auto& child : m_children)
        {
            if (child) child->m_parent = nullptr;
        }
        m_children.clear();
    }

    UINode* UINode::GetChild(usize index) const
    {
        return index < m_children.size() ? m_children[index].get() : nullptr;
    }

    UINode* UINode::FindByName(std::string_view name) const
    {
        for (const auto& child : m_children)
        {
            if (!child) continue;
            if (child->m_name == name) return child.get();
            if (UINode* found = child->FindByName(name)) return found;
        }
        return nullptr;
    }

    UINode* UINode::GetRoot()
    {
        UINode* current = this;
        while (current->m_parent != nullptr)
        {
            current = current->m_parent;
        }
        return current;
    }

    const UINode* UINode::GetRoot() const
    {
        const UINode* current = this;
        while (current->m_parent != nullptr)
        {
            current = current->m_parent;
        }
        return current;
    }

    void UINode::ComputeLayout(const UIRect& parentRect)
    {
        if (m_visibility == UIVisibility::Collapsed)
        {
            m_computedRect = UIRect::Zero();
            return;
        }

        const UIVector2 desired = MeasureDesiredSize();
        m_computedRect = ComputeRect(m_layout, parentRect, desired);
        OnLayoutComputed();

        const UIRect contentRect = GetContentRect();
        for (auto& child : m_children)
        {
            if (child && child->GetVisibility() != UIVisibility::Collapsed)
            {
                child->ComputeLayout(contentRect);
            }
        }
    }

    void UINode::OnPointerEnter(UIPointerEvent& e)
    {
        m_hovered = true;
        e.type = UIEventType::PointerEnter;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnPointerExit(UIPointerEvent& e)
    {
        m_hovered = false;
        e.type = UIEventType::PointerExit;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnPointerDown(UIPointerEvent& e)
    {
        e.type = UIEventType::PointerDown;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnPointerUp(UIPointerEvent& e)
    {
        e.type = UIEventType::PointerUp;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnPointerMove(UIPointerEvent& e)
    {
        e.type = UIEventType::PointerMove;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnClick(UIPointerEvent& e)
    {
        e.type = UIEventType::Click;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnKeyDown(UIKeyEvent& e)
    {
        e.type = UIEventType::KeyDown;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnKeyUp(UIKeyEvent& e)
    {
        e.type = UIEventType::KeyUp;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnTextInput(UITextInputEvent& e)
    {
        e.type = UIEventType::TextInput;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnFocusGained()
    {
        m_focused = true;
        UIEventData e;
        e.type = UIEventType::FocusGained;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnFocusLost()
    {
        m_focused = false;
        UIEventData e;
        e.type = UIEventType::FocusLost;
        m_eventDispatcher.Dispatch(e);
    }

    void UINode::OnScroll(UIScrollEvent& e)
    {
        e.type = UIEventType::Scroll;
        m_eventDispatcher.Dispatch(e);
    }

    bool UINode::HitTest(UIVector2 screenPos) const
    {
        return IsVisible() && m_computedRect.Contains(screenPos);
    }

    UINode* UINode::HitTestTree(UIVector2 screenPos)
    {
        if (!IsVisible()) return nullptr;

        // Check children in reverse draw order (front-most first).
        for (auto it = m_children.rbegin(); it != m_children.rend(); ++it)
        {
            if (*it)
            {
                if (UINode* hit = (*it)->HitTestTree(screenPos))
                {
                    return hit;
                }
            }
        }

        if (m_enabled && HitTest(screenPos))
        {
            return this;
        }
        return nullptr;
    }

    void UINode::OnDraw(UIRenderer&)
    {
    }

    void UINode::DrawTree(UIRenderer& renderer)
    {
        if (!IsVisible()) return;

        OnDraw(renderer);
        for (auto& child : m_children)
        {
            if (child)
            {
                child->DrawTree(renderer);
            }
        }
    }
}
