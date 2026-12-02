// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"

namespace lacrima::ui
{
    class UIScrollView : public UINode
    {
    public:
        explicit UIScrollView(std::string name = "UIScrollView",
                              UIOrientation scrollDirection = UIOrientation::Vertical);

        UIOrientation GetScrollDirection() const { return m_scrollDirection; }
        void SetScrollDirection(UIOrientation dir) { m_scrollDirection = dir; }

        f32 GetScrollOffset() const { return m_scrollOffset; }
        void SetScrollOffset(f32 offset);
        f32 GetMaxScrollOffset() const { return m_maxScrollOffset; }

        f32 GetScrollSpeed() const { return m_scrollSpeed; }
        void SetScrollSpeed(f32 speed) { m_scrollSpeed = speed; }

        void ComputeLayout(const UIRect& parentRect) override;
        void OnScroll(UIScrollEvent& e) override;
        void OnDraw(UIRenderer& renderer) override;
        void DrawTree(UIRenderer& renderer) override;

    private:
        UIOrientation m_scrollDirection = UIOrientation::Vertical;
        f32 m_scrollOffset    = 0.0f;
        f32 m_maxScrollOffset = 0.0f;
        f32 m_contentExtent   = 0.0f;
        f32 m_scrollSpeed     = 32.0f;
    };
}
