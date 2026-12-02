// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "ui/core/UIAnchor.h"
#include "ui/core/UIEvent.h"
#include "ui/core/UITypes.h"

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace lacrima::ui
{
    class UIRenderer;

    class UINode
    {
    public:
        explicit UINode(std::string name = "UINode");
        virtual ~UINode();

        UINode(const UINode&) = delete;
        UINode& operator=(const UINode&) = delete;

        // Identity
        u64 GetId() const { return m_id; }
        const std::string& GetName() const { return m_name; }
        void SetName(std::string name) { m_name = std::move(name); }

        // Tree hierarchy
        UINode* AddChild(std::unique_ptr<UINode> child);
        bool RemoveChild(UINode* child);
        void RemoveAllChildren();
        UINode* GetChild(usize index) const;
        usize GetChildCount() const { return m_children.size(); }
        UINode* FindByName(std::string_view name) const;
        UINode* GetParent() const { return m_parent; }
        UINode* GetRoot();
        const UINode* GetRoot() const;

        // Layout
        UILayoutParams& Layout() { return m_layout; }
        const UILayoutParams& Layout() const { return m_layout; }
        void SetLayout(const UILayoutParams& layout) { m_layout = layout; }

        const UIRect& GetComputedRect() const { return m_computedRect; }
        UIRect GetContentRect() const { return m_computedRect.Shrink(m_padding); }

        const UIPadding& GetPadding() const { return m_padding; }
        void SetPadding(const UIPadding& padding) { m_padding = padding; }

        virtual UIVector2 MeasureDesiredSize() const { return { 0.0f, 0.0f }; }
        virtual void ComputeLayout(const UIRect& parentRect);
        virtual void OnLayoutComputed() {}

        // Visibility & Interaction
        UIVisibility GetVisibility() const { return m_visibility; }
        void SetVisibility(UIVisibility visibility) { m_visibility = visibility; }
        bool IsVisible() const { return m_visibility == UIVisibility::Visible; }

        bool IsEnabled() const { return m_enabled; }
        void SetEnabled(bool enabled) { m_enabled = enabled; }

        UIFocusMode GetFocusMode() const { return m_focusMode; }
        void SetFocusMode(UIFocusMode mode) { m_focusMode = mode; }

        bool IsFocused() const { return m_focused; }
        bool IsHovered() const { return m_hovered; }
        bool IsInteractable() const { return IsVisible() && m_enabled && m_focusMode != UIFocusMode::None; }

        // Events
        u64 On(UIEventType type, UIEventCallback callback)
        {
            return m_eventDispatcher.AddListener(type, std::move(callback));
        }

        UIEventDispatcher& Events() { return m_eventDispatcher; }

        virtual void OnPointerEnter(UIPointerEvent& e);
        virtual void OnPointerExit(UIPointerEvent& e);
        virtual void OnPointerDown(UIPointerEvent& e);
        virtual void OnPointerUp(UIPointerEvent& e);
        virtual void OnPointerMove(UIPointerEvent& e);
        virtual void OnClick(UIPointerEvent& e);
        virtual void OnKeyDown(UIKeyEvent& e);
        virtual void OnKeyUp(UIKeyEvent& e);
        virtual void OnTextInput(UITextInputEvent& e);
        virtual void OnFocusGained();
        virtual void OnFocusLost();
        virtual void OnScroll(UIScrollEvent& e);

        // Hit testing & Rendering
        virtual bool HitTest(UIVector2 screenPos) const;
        UINode* HitTestTree(UIVector2 screenPos);

        virtual void OnDraw(UIRenderer& renderer);
        virtual void DrawTree(UIRenderer& renderer);

        // Style
        const std::string& GetStyleClass() const { return m_styleClass; }
        void SetStyleClass(std::string styleClass) { m_styleClass = std::move(styleClass); }

    protected:
        std::string m_name;
        u64 m_id = 0;

        UINode* m_parent = nullptr;
        std::vector<std::unique_ptr<UINode>> m_children;

        UILayoutParams m_layout{};
        UIRect m_computedRect{};
        UIPadding m_padding{};

        UIVisibility m_visibility = UIVisibility::Visible;
        bool m_enabled = true;
        bool m_focused = false;
        bool m_hovered = false;
        UIFocusMode m_focusMode = UIFocusMode::None;

        UIEventDispatcher m_eventDispatcher;
        std::string m_styleClass;
    };
}
