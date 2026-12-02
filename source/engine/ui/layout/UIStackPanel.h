// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UINode.h"

namespace lacrima::ui
{
    class UIStackPanel : public UINode
    {
    public:
        explicit UIStackPanel(std::string name = "UIStackPanel",
                              UIOrientation orientation = UIOrientation::Vertical,
                              f32 spacing = 4.0f);

        UIOrientation GetOrientation() const { return m_orientation; }
        void SetOrientation(UIOrientation orientation) { m_orientation = orientation; }

        f32 GetSpacing() const { return m_spacing; }
        void SetSpacing(f32 spacing) { m_spacing = spacing; }

        bool GetAutoSize() const { return m_autoSize; }
        void SetAutoSize(bool autoSize) { m_autoSize = autoSize; }

        UIVector2 MeasureDesiredSize() const override;
        void ComputeLayout(const UIRect& parentRect) override;

    private:
        UIOrientation m_orientation = UIOrientation::Vertical;
        f32 m_spacing   = 4.0f;
        bool m_autoSize = false;
    };
}
