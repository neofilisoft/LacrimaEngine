// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"

namespace lacrima::ui
{
    class UIGridPanel : public UINode
    {
    public:
        explicit UIGridPanel(std::string name = "UIGridPanel",
                             u32 columns = 4,
                             f32 cellWidth = 64.0f,
                             f32 cellHeight = 64.0f,
                             f32 spacing = 4.0f);

        u32 GetColumns() const { return m_columns; }
        void SetColumns(u32 columns) { m_columns = columns > 0 ? columns : 1; }

        f32 GetCellWidth() const { return m_cellWidth; }
        f32 GetCellHeight() const { return m_cellHeight; }
        void SetCellSize(f32 width, f32 height) { m_cellWidth = width; m_cellHeight = height; }

        f32 GetHorizontalSpacing() const { return m_hSpacing; }
        f32 GetVerticalSpacing() const { return m_vSpacing; }
        void SetSpacing(f32 horizontal, f32 vertical) { m_hSpacing = horizontal; m_vSpacing = vertical; }

        UIVector2 MeasureDesiredSize() const override;
        void ComputeLayout(const UIRect& parentRect) override;

    private:
        u32 m_columns    = 4;
        f32 m_cellWidth  = 64.0f;
        f32 m_cellHeight = 64.0f;
        f32 m_hSpacing   = 4.0f;
        f32 m_vSpacing   = 4.0f;
    };
}
