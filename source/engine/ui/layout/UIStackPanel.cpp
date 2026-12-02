// Copyright Neofilisoft. All Rights Reserved.
#include "ui/layout/UIStackPanel.h"

#include <algorithm>

namespace lacrima::ui
{
    UIStackPanel::UIStackPanel(std::string name, UIOrientation orientation, f32 spacing)
        : UINode(std::move(name))
        , m_orientation(orientation)
        , m_spacing(spacing)
    {
    }

    UIVector2 UIStackPanel::MeasureDesiredSize() const
    {
        f32 totalMain  = 0.0f;
        f32 maxCross   = 0.0f;
        usize visibleCount = 0;

        for (const auto& child : m_children)
        {
            if (!child || child->GetVisibility() == UIVisibility::Collapsed) continue;
            const UIVector2 childDesired = child->MeasureDesiredSize();
            const auto& cl = child->Layout();
            const f32 cw = cl.width.mode == UISizeMode::Fixed ? cl.width.value : childDesired.x;
            const f32 ch = cl.height.mode == UISizeMode::Fixed ? cl.height.value : childDesired.y;

            if (m_orientation == UIOrientation::Vertical)
            {
                totalMain += ch + cl.offset.Vertical();
                maxCross = std::max(maxCross, cw + cl.offset.Horizontal());
            }
            else
            {
                totalMain += cw + cl.offset.Horizontal();
                maxCross = std::max(maxCross, ch + cl.offset.Vertical());
            }
            ++visibleCount;
        }

        if (visibleCount > 1)
        {
            totalMain += m_spacing * static_cast<f32>(visibleCount - 1);
        }

        if (m_orientation == UIOrientation::Vertical)
        {
            return { maxCross + m_padding.Horizontal(), totalMain + m_padding.Vertical() };
        }
        return { totalMain + m_padding.Horizontal(), maxCross + m_padding.Vertical() };
    }

    void UIStackPanel::ComputeLayout(const UIRect& parentRect)
    {
        if (m_visibility == UIVisibility::Collapsed)
        {
            m_computedRect = UIRect::Zero();
            return;
        }

        const UIVector2 desired = MeasureDesiredSize();
        m_computedRect = ComputeRect(m_layout, parentRect, desired);
        OnLayoutComputed();

        const UIRect content = GetContentRect();
        f32 cursor = (m_orientation == UIOrientation::Vertical) ? content.y : content.x;

        for (auto& child : m_children)
        {
            if (!child || child->GetVisibility() == UIVisibility::Collapsed) continue;

            const UIVector2 childDesired = child->MeasureDesiredSize();
            const auto& cl = child->Layout();

            if (m_orientation == UIOrientation::Vertical)
            {
                const f32 childH = ResolveSizeAxis(cl.height, content.height, childDesired.y);
                const UIRect slotRect = {
                    content.x,
                    cursor,
                    content.width,
                    childH + cl.offset.Vertical()
                };
                child->ComputeLayout(slotRect);
                cursor += child->GetComputedRect().height + cl.offset.Vertical() + m_spacing;
            }
            else
            {
                const f32 childW = ResolveSizeAxis(cl.width, content.width, childDesired.x);
                const UIRect slotRect = {
                    cursor,
                    content.y,
                    childW + cl.offset.Horizontal(),
                    content.height
                };
                child->ComputeLayout(slotRect);
                cursor += child->GetComputedRect().width + cl.offset.Horizontal() + m_spacing;
            }
        }
    }
}
