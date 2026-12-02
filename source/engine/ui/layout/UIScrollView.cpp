// Copyright Neofilisoft. All Rights Reserved.
#include "ui/layout/UIScrollView.h"

#include "ui/render/UIRenderer.h"
#include "ui/style/UITheme.h"

#include <algorithm>

namespace lacrima::ui
{
    UIScrollView::UIScrollView(std::string name, UIOrientation scrollDirection)
        : UINode(std::move(name))
        , m_scrollDirection(scrollDirection)
    {
        m_focusMode = UIFocusMode::Click;
    }

    void UIScrollView::SetScrollOffset(f32 offset)
    {
        m_scrollOffset = std::clamp(offset, 0.0f, m_maxScrollOffset);
    }

    void UIScrollView::ComputeLayout(const UIRect& parentRect)
    {
        if (m_visibility == UIVisibility::Collapsed)
        {
            m_computedRect = UIRect::Zero();
            return;
        }

        const UIVector2 desired = MeasureDesiredSize();
        m_computedRect = ComputeRect(m_layout, parentRect, desired);
        OnLayoutComputed();

        const UIRect viewport = GetContentRect();
        f32 maxExtent = 0.0f;

        // First pass: lay out children relative to scrolled origin.
        UIRect virtualContent = viewport;
        if (m_scrollDirection == UIOrientation::Vertical)
        {
            virtualContent.y -= m_scrollOffset;
        }
        else
        {
            virtualContent.x -= m_scrollOffset;
        }

        for (auto& child : m_children)
        {
            if (!child || child->GetVisibility() == UIVisibility::Collapsed) continue;
            child->ComputeLayout(virtualContent);
            const UIRect& cr = child->GetComputedRect();
            if (m_scrollDirection == UIOrientation::Vertical)
            {
                maxExtent = std::max(maxExtent, (cr.y + cr.height) - virtualContent.y);
            }
            else
            {
                maxExtent = std::max(maxExtent, (cr.x + cr.width) - virtualContent.x);
            }
        }

        m_contentExtent = maxExtent;
        const f32 viewportExtent = (m_scrollDirection == UIOrientation::Vertical) ? viewport.height : viewport.width;
        m_maxScrollOffset = std::max(0.0f, m_contentExtent - viewportExtent);
        m_scrollOffset = std::clamp(m_scrollOffset, 0.0f, m_maxScrollOffset);
    }

    void UIScrollView::OnScroll(UIScrollEvent& e)
    {
        const f32 delta = (m_scrollDirection == UIOrientation::Vertical) ? e.deltaY : e.deltaX;
        SetScrollOffset(m_scrollOffset - delta * m_scrollSpeed);
        ComputeLayout(m_parent ? m_parent->GetContentRect() : m_computedRect);
        e.handled = true;
        UINode::OnScroll(e);
    }

    void UIScrollView::OnDraw(UIRenderer& renderer)
    {
        const UIBoxStyle& box = UITheme::Get().GetBoxStyle(m_styleClass);
        if (box.backgroundColor.a > 0.001f || box.borderWidth > 0.0f)
        {
            renderer.DrawBorderedRect(m_computedRect, box.backgroundColor, box.borderColor, box.borderWidth, box.cornerRadius);
        }

        // Clip children inside viewport; PopScissor is balanced by overriding DrawTree or drawing scrollbar on top.
        // Here we draw the scrollbar indicator if scrollable.
        if (m_maxScrollOffset > 0.0f)
        {
            const UIScrollBarStyle& sb = UITheme::Get().GetScrollBarStyle(m_styleClass);
            const UIRect content = GetContentRect();

            if (m_scrollDirection == UIOrientation::Vertical)
            {
                const UIRect trackRect = {
                    content.x + content.width - sb.width,
                    content.y,
                    sb.width,
                    content.height
                };
                renderer.DrawRoundedRect(trackRect, sb.track.backgroundColor, sb.track.cornerRadius);

                const f32 ratio = content.height / std::max(m_contentExtent, 1.0f);
                const f32 thumbH = std::max(sb.minThumbLength, content.height * ratio);
                const f32 scrollFrac = m_scrollOffset / m_maxScrollOffset;
                const f32 thumbY = content.y + scrollFrac * (content.height - thumbH);

                const UIRect thumbRect = { trackRect.x, thumbY, sb.width, thumbH };
                renderer.DrawRoundedRect(thumbRect, sb.thumb.backgroundColor, sb.thumb.cornerRadius);
            }
            else
            {
                const UIRect trackRect = {
                    content.x,
                    content.y + content.height - sb.width,
                    content.width,
                    sb.width
                };
                renderer.DrawRoundedRect(trackRect, sb.track.backgroundColor, sb.track.cornerRadius);

                const f32 ratio = content.width / std::max(m_contentExtent, 1.0f);
                const f32 thumbW = std::max(sb.minThumbLength, content.width * ratio);
                const f32 scrollFrac = m_scrollOffset / m_maxScrollOffset;
                const f32 thumbX = content.x + scrollFrac * (content.width - thumbW);

                const UIRect thumbRect = { thumbX, trackRect.y, thumbW, sb.width };
                renderer.DrawRoundedRect(thumbRect, sb.thumb.backgroundColor, sb.thumb.cornerRadius);
            }
        }
    }

    void UIScrollView::DrawTree(UIRenderer& renderer)
    {
        if (!IsVisible()) return;

        OnDraw(renderer);
        renderer.PushScissor(GetContentRect());
        for (auto& child : m_children)
        {
            if (child)
            {
                child->DrawTree(renderer);
            }
        }
        renderer.PopScissor();
    }
}
