// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UITypes.h"

#include <algorithm>
#include <cmath>

namespace lacrima::ui
{
    // Normalized anchor [0..1] relative to parent content rect, plus pivot [0..1].
    struct UIAnchor
    {
        UIVector2 min   = { 0.0f, 0.0f };
        UIVector2 max   = { 0.0f, 0.0f };
        UIVector2 pivot = { 0.0f, 0.0f };

        static constexpr UIAnchor TopLeft()           { return { { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f } }; }
        static constexpr UIAnchor TopCenter()         { return { { 0.5f, 0.0f }, { 0.5f, 0.0f }, { 0.5f, 0.0f } }; }
        static constexpr UIAnchor TopRight()          { return { { 1.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 0.0f } }; }
        static constexpr UIAnchor MiddleLeft()        { return { { 0.0f, 0.5f }, { 0.0f, 0.5f }, { 0.0f, 0.5f } }; }
        static constexpr UIAnchor Center()            { return { { 0.5f, 0.5f }, { 0.5f, 0.5f }, { 0.5f, 0.5f } }; }
        static constexpr UIAnchor MiddleRight()       { return { { 1.0f, 0.5f }, { 1.0f, 0.5f }, { 1.0f, 0.5f } }; }
        static constexpr UIAnchor BottomLeft()        { return { { 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 1.0f } }; }
        static constexpr UIAnchor BottomCenter()      { return { { 0.5f, 1.0f }, { 0.5f, 1.0f }, { 0.5f, 1.0f } }; }
        static constexpr UIAnchor BottomRight()       { return { { 1.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 1.0f } }; }
        static constexpr UIAnchor StretchHorizontal() { return { { 0.0f, 0.5f }, { 1.0f, 0.5f }, { 0.5f, 0.5f } }; }
        static constexpr UIAnchor StretchVertical()   { return { { 0.5f, 0.0f }, { 0.5f, 1.0f }, { 0.5f, 0.5f } }; }
        static constexpr UIAnchor StretchAll()        { return { { 0.0f, 0.0f }, { 1.0f, 1.0f }, { 0.5f, 0.5f } }; }
    };

    struct UILayoutParams
    {
        UIAnchor anchor = UIAnchor::TopLeft();
        UIMargin offset{};
        UISizeValue width  = UISizeValue::Pixels(100.0f);
        UISizeValue height = UISizeValue::Pixels(32.0f);
        UIHorizontalAlignment hAlign = UIHorizontalAlignment::Left;
        UIVerticalAlignment   vAlign = UIVerticalAlignment::Top;
    };

    inline f32 ResolveSizeAxis(const UISizeValue& size, f32 parentSpan, f32 autoSize)
    {
        switch (size.mode)
        {
            case UISizeMode::Fixed:
                return std::max(0.0f, size.value);
            case UISizeMode::Percentage:
                return std::max(0.0f, parentSpan * (size.value * 0.01f));
            case UISizeMode::Auto:
                return std::max(0.0f, autoSize);
        }
        return 0.0f;
    }

    inline UIRect ComputeRect(const UILayoutParams& params, const UIRect& parentRect, const UIVector2& autoSize = { 0.0f, 0.0f })
    {
        constexpr f32 kEpsilon = 0.0001f;
        const bool stretchX = std::fabs(params.anchor.max.x - params.anchor.min.x) > kEpsilon;
        const bool stretchY = std::fabs(params.anchor.max.y - params.anchor.min.y) > kEpsilon;

        f32 outX = 0.0f;
        f32 outW = 0.0f;
        if (stretchX)
        {
            const f32 leftEdge  = parentRect.x + parentRect.width * params.anchor.min.x + params.offset.left;
            const f32 rightEdge = parentRect.x + parentRect.width * params.anchor.max.x - params.offset.right;
            outX = leftEdge;
            outW = std::max(0.0f, rightEdge - leftEdge);
        }
        else
        {
            outW = ResolveSizeAxis(params.width, parentRect.width, autoSize.x);
            const f32 anchorX = parentRect.x + parentRect.width * params.anchor.min.x;
            outX = anchorX + params.offset.left - params.offset.right - outW * params.anchor.pivot.x;
        }

        f32 outY = 0.0f;
        f32 outH = 0.0f;
        if (stretchY)
        {
            const f32 topEdge    = parentRect.y + parentRect.height * params.anchor.min.y + params.offset.top;
            const f32 bottomEdge = parentRect.y + parentRect.height * params.anchor.max.y - params.offset.bottom;
            outY = topEdge;
            outH = std::max(0.0f, bottomEdge - topEdge);
        }
        else
        {
            outH = ResolveSizeAxis(params.height, parentRect.height, autoSize.y);
            const f32 anchorY = parentRect.y + parentRect.height * params.anchor.min.y;
            outY = anchorY + params.offset.top - params.offset.bottom - outH * params.anchor.pivot.y;
        }

        return { outX, outY, outW, outH };
    }
}
