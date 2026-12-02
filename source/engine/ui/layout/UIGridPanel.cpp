// Copyright Neofilisoft. All Rights Reserved.
#include "ui/layout/UIGridPanel.h"

#include <algorithm>

namespace lacrima::ui
{
    UIGridPanel::UIGridPanel(std::string name, u32 columns, f32 cellWidth, f32 cellHeight, f32 spacing)
        : UINode(std::move(name))
        , m_columns(columns > 0 ? columns : 1)
        , m_cellWidth(cellWidth)
        , m_cellHeight(cellHeight)
        , m_hSpacing(spacing)
        , m_vSpacing(spacing)
    {
    }

    UIVector2 UIGridPanel::MeasureDesiredSize() const
    {
        u32 visibleCount = 0;
        for (const auto& child : m_children)
        {
            if (child && child->GetVisibility() != UIVisibility::Collapsed)
            {
                ++visibleCount;
            }
        }

        if (visibleCount == 0)
        {
            return { m_padding.Horizontal(), m_padding.Vertical() };
        }

        const u32 usedCols = std::min(m_columns, visibleCount);
        const u32 rows = (visibleCount + m_columns - 1) / m_columns;

        const f32 w = static_cast<f32>(usedCols) * m_cellWidth +
                      static_cast<f32>(usedCols > 0 ? usedCols - 1 : 0) * m_hSpacing +
                      m_padding.Horizontal();
        const f32 h = static_cast<f32>(rows) * m_cellHeight +
                      static_cast<f32>(rows > 0 ? rows - 1 : 0) * m_vSpacing +
                      m_padding.Vertical();

        return { w, h };
    }

    void UIGridPanel::ComputeLayout(const UIRect& parentRect)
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
        u32 slotIndex = 0;

        for (auto& child : m_children)
        {
            if (!child || child->GetVisibility() == UIVisibility::Collapsed) continue;

            const u32 col = slotIndex % m_columns;
            const u32 row = slotIndex / m_columns;

            const UIRect cellRect = {
                content.x + static_cast<f32>(col) * (m_cellWidth + m_hSpacing),
                content.y + static_cast<f32>(row) * (m_cellHeight + m_vSpacing),
                m_cellWidth,
                m_cellHeight
            };

            child->ComputeLayout(cellRect);
            ++slotIndex;
        }
    }
}
