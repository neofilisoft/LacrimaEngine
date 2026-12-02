// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"

#include <algorithm>
#include <cmath>

namespace lacrima::ui
{
    struct UIColor
    {
        f32 r = 1.0f;
        f32 g = 1.0f;
        f32 b = 1.0f;
        f32 a = 1.0f;

        constexpr UIColor() = default;
        constexpr UIColor(f32 r_, f32 g_, f32 b_, f32 a_ = 1.0f)
            : r(r_), g(g_), b(b_), a(a_) {}

        static constexpr UIColor White() { return { 1.0f, 1.0f, 1.0f, 1.0f }; }
        static constexpr UIColor Black() { return { 0.0f, 0.0f, 0.0f, 1.0f }; }
        static constexpr UIColor Clear() { return { 0.0f, 0.0f, 0.0f, 0.0f }; }
        static constexpr UIColor Red()   { return { 1.0f, 0.0f, 0.0f, 1.0f }; }
        static constexpr UIColor Green() { return { 0.0f, 1.0f, 0.0f, 1.0f }; }
        static constexpr UIColor Blue()  { return { 0.0f, 0.0f, 1.0f, 1.0f }; }
        static constexpr UIColor Gray()  { return { 0.5f, 0.5f, 0.5f, 1.0f }; }

        // Parses 0xRRGGBBAA (or 0xRRGGBB when hasAlpha == false).
        static constexpr UIColor FromHex(u32 hex, bool hasAlpha = true)
        {
            if (hasAlpha)
            {
                return {
                    static_cast<f32>((hex >> 24) & 0xFF) / 255.0f,
                    static_cast<f32>((hex >> 16) & 0xFF) / 255.0f,
                    static_cast<f32>((hex >>  8) & 0xFF) / 255.0f,
                    static_cast<f32>((hex >>  0) & 0xFF) / 255.0f
                };
            }
            return {
                static_cast<f32>((hex >> 16) & 0xFF) / 255.0f,
                static_cast<f32>((hex >>  8) & 0xFF) / 255.0f,
                static_cast<f32>((hex >>  0) & 0xFF) / 255.0f,
                1.0f
            };
        }

        static constexpr UIColor Lerp(const UIColor& a_, const UIColor& b_, f32 t)
        {
            const f32 clamped = std::clamp(t, 0.0f, 1.0f);
            return {
                a_.r + (b_.r - a_.r) * clamped,
                a_.g + (b_.g - a_.g) * clamped,
                a_.b + (b_.b - a_.b) * clamped,
                a_.a + (b_.a - a_.a) * clamped
            };
        }

        constexpr UIColor WithAlpha(f32 newAlpha) const
        {
            return { r, g, b, newAlpha };
        }

        constexpr UIColor operator*(f32 scalar) const
        {
            return { r * scalar, g * scalar, b * scalar, a * scalar };
        }

        constexpr UIColor operator+(const UIColor& other) const
        {
            return { r + other.r, g + other.g, b + other.b, a + other.a };
        }

        constexpr bool operator==(const UIColor& other) const = default;
    };

    struct UIMargin
    {
        f32 left   = 0.0f;
        f32 top    = 0.0f;
        f32 right  = 0.0f;
        f32 bottom = 0.0f;

        constexpr UIMargin() = default;
        constexpr explicit UIMargin(f32 uniform)
            : left(uniform), top(uniform), right(uniform), bottom(uniform) {}
        constexpr UIMargin(f32 horizontal, f32 vertical)
            : left(horizontal), top(vertical), right(horizontal), bottom(vertical) {}
        constexpr UIMargin(f32 l, f32 t, f32 r, f32 b)
            : left(l), top(t), right(r), bottom(b) {}

        constexpr f32 Horizontal() const { return left + right; }
        constexpr f32 Vertical() const { return top + bottom; }
    };

    struct UIPadding
    {
        f32 left   = 0.0f;
        f32 top    = 0.0f;
        f32 right  = 0.0f;
        f32 bottom = 0.0f;

        constexpr UIPadding() = default;
        constexpr explicit UIPadding(f32 uniform)
            : left(uniform), top(uniform), right(uniform), bottom(uniform) {}
        constexpr UIPadding(f32 horizontal, f32 vertical)
            : left(horizontal), top(vertical), right(horizontal), bottom(vertical) {}
        constexpr UIPadding(f32 l, f32 t, f32 r, f32 b)
            : left(l), top(t), right(r), bottom(b) {}

        constexpr f32 Horizontal() const { return left + right; }
        constexpr f32 Vertical() const { return top + bottom; }
    };

    struct UIVector2
    {
        f32 x = 0.0f;
        f32 y = 0.0f;

        constexpr UIVector2() = default;
        constexpr UIVector2(f32 x_, f32 y_) : x(x_), y(y_) {}

        static constexpr UIVector2 Zero() { return { 0.0f, 0.0f }; }
        static constexpr UIVector2 One()  { return { 1.0f, 1.0f }; }

        constexpr UIVector2 operator+(const UIVector2& other) const { return { x + other.x, y + other.y }; }
        constexpr UIVector2 operator-(const UIVector2& other) const { return { x - other.x, y - other.y }; }
        constexpr UIVector2 operator*(f32 scalar) const { return { x * scalar, y * scalar }; }
        constexpr UIVector2 operator/(f32 scalar) const { return { x / scalar, y / scalar }; }

        constexpr UIVector2& operator+=(const UIVector2& other) { x += other.x; y += other.y; return *this; }
        constexpr UIVector2& operator-=(const UIVector2& other) { x -= other.x; y -= other.y; return *this; }

        constexpr bool operator==(const UIVector2& other) const = default;
    };

    struct UIRect
    {
        f32 x      = 0.0f;
        f32 y      = 0.0f;
        f32 width  = 0.0f;
        f32 height = 0.0f;

        constexpr UIRect() = default;
        constexpr UIRect(f32 x_, f32 y_, f32 w_, f32 h_)
            : x(x_), y(y_), width(w_), height(h_) {}

        static constexpr UIRect Zero() { return { 0.0f, 0.0f, 0.0f, 0.0f }; }

        constexpr UIVector2 Min() const { return { x, y }; }
        constexpr UIVector2 Max() const { return { x + width, y + height }; }
        constexpr UIVector2 Center() const { return { x + width * 0.5f, y + height * 0.5f }; }

        constexpr bool Contains(const UIVector2& pt) const
        {
            return pt.x >= x && pt.x <= (x + width) &&
                   pt.y >= y && pt.y <= (y + height);
        }

        constexpr bool Intersects(const UIRect& other) const
        {
            return x < (other.x + other.width) && (x + width) > other.x &&
                   y < (other.y + other.height) && (y + height) > other.y;
        }

        constexpr UIRect Intersected(const UIRect& other) const
        {
            const f32 nx = std::max(x, other.x);
            const f32 ny = std::max(y, other.y);
            const f32 nr = std::min(x + width, other.x + other.width);
            const f32 nb = std::min(y + height, other.y + other.height);
            return { nx, ny, std::max(0.0f, nr - nx), std::max(0.0f, nb - ny) };
        }

        constexpr UIRect Shrink(const UIPadding& p) const
        {
            return {
                x + p.left,
                y + p.top,
                std::max(0.0f, width - p.Horizontal()),
                std::max(0.0f, height - p.Vertical())
            };
        }

        constexpr UIRect Expand(const UIMargin& m) const
        {
            return {
                x - m.left,
                y - m.top,
                width + m.Horizontal(),
                height + m.Vertical()
            };
        }

        constexpr bool operator==(const UIRect& other) const = default;
    };

    enum class UIVisibility : u8
    {
        Visible = 0,   // Drawn and participates in layout
        Hidden,        // Not drawn, still occupies layout space
        Collapsed      // Not drawn and excluded from layout
    };

    enum class UIHorizontalAlignment : u8
    {
        Left = 0,
        Center,
        Right,
        Stretch
    };

    enum class UIVerticalAlignment : u8
    {
        Top = 0,
        Center,
        Bottom,
        Stretch
    };

    enum class UIOrientation : u8
    {
        Horizontal = 0,
        Vertical
    };

    enum class UIOverflow : u8
    {
        Visible = 0,
        Hidden,
        Scroll
    };

    enum class UISizeMode : u8
    {
        Fixed = 0,     // Logical pixels
        Percentage,    // Fraction [0..1] or [0..100] -> treated as [0..100] percent of parent
        Auto           // Sized by content
    };

    struct UISizeValue
    {
        UISizeMode mode = UISizeMode::Fixed;
        f32 value = 0.0f;

        static constexpr UISizeValue Pixels(f32 px) { return { UISizeMode::Fixed, px }; }
        static constexpr UISizeValue Percent(f32 pct) { return { UISizeMode::Percentage, pct }; }
        static constexpr UISizeValue Auto() { return { UISizeMode::Auto, 0.0f }; }
    };

    enum class UIFocusMode : u8
    {
        None = 0,
        Click,
        All
    };
}
