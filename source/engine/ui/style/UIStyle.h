// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "ui/core/UITypes.h"

#include <string>

namespace lacrima::ui
{
    struct UITextStyle
    {
        UIColor color = UIColor::FromHex(0xEEEEEEFF);
        std::string fontFamily = "default";
        f32 fontSize = 16.0f;
        bool bold   = false;
        bool italic = false;
        UIHorizontalAlignment alignment = UIHorizontalAlignment::Left;
    };

    struct UIBoxStyle
    {
        UIColor backgroundColor = UIColor::FromHex(0x1E1E26FF);
        UIColor borderColor     = UIColor::FromHex(0x3A3A4AFF);
        f32 borderWidth         = 1.0f;
        f32 cornerRadius        = 4.0f;
    };

    struct UIButtonStyle
    {
        UIBoxStyle normal   { UIColor::FromHex(0x2A2A36FF), UIColor::FromHex(0x454558FF), 1.0f, 4.0f };
        UIBoxStyle hovered  { UIColor::FromHex(0x385888FF), UIColor::FromHex(0x5588CCFF), 1.0f, 4.0f };
        UIBoxStyle pressed  { UIColor::FromHex(0x24426EFF), UIColor::FromHex(0x4477BBFF), 1.0f, 4.0f };
        UIBoxStyle disabled { UIColor::FromHex(0x1C1C22FF), UIColor::FromHex(0x2C2C34FF), 1.0f, 4.0f };

        UITextStyle textNormal   { UIColor::FromHex(0xF0F0F5FF), "default", 15.0f, false, false, UIHorizontalAlignment::Center };
        UITextStyle textHovered  { UIColor::FromHex(0xFFFFFFFF), "default", 15.0f, false, false, UIHorizontalAlignment::Center };
        UITextStyle textPressed  { UIColor::FromHex(0xDDDDFFFF), "default", 15.0f, false, false, UIHorizontalAlignment::Center };
        UITextStyle textDisabled { UIColor::FromHex(0x707080FF), "default", 15.0f, false, false, UIHorizontalAlignment::Center };

        UIPadding padding{ 12.0f, 6.0f };

        const UIBoxStyle& ResolveBox(bool isHovered, bool isPressed, bool isEnabled) const
        {
            if (!isEnabled) return disabled;
            if (isPressed)  return pressed;
            if (isHovered)  return hovered;
            return normal;
        }

        const UITextStyle& ResolveText(bool isHovered, bool isPressed, bool isEnabled) const
        {
            if (!isEnabled) return textDisabled;
            if (isPressed)  return textPressed;
            if (isHovered)  return textHovered;
            return textNormal;
        }
    };

    struct UIProgressBarStyle
    {
        UIBoxStyle background { UIColor::FromHex(0x14141CFF), UIColor::FromHex(0x333344FF), 1.0f, 4.0f };
        UIColor fillColor     = UIColor::FromHex(0x33B866FF);
        UIColor fillColorMid  = UIColor::FromHex(0xE6B81AFF);
        UIColor fillColorLow  = UIColor::FromHex(0xD92E2EFF);
        f32 lowThreshold      = 0.25f;
        f32 midThreshold      = 0.55f;
        f32 height            = 18.0f;
        f32 cornerRadius      = 4.0f;

        UIColor ResolveFillColor(f32 normalizedValue) const
        {
            if (normalizedValue <= lowThreshold) return fillColorLow;
            if (normalizedValue <= midThreshold) return fillColorMid;
            return fillColor;
        }
    };

    struct UIScrollBarStyle
    {
        UIBoxStyle track        { UIColor::FromHex(0x121218FF), UIColor::Clear(), 0.0f, 3.0f };
        UIBoxStyle thumb        { UIColor::FromHex(0x404054FF), UIColor::Clear(), 0.0f, 3.0f };
        UIBoxStyle thumbHovered { UIColor::FromHex(0x5A5A78FF), UIColor::Clear(), 0.0f, 3.0f };
        f32 width               = 10.0f;
        f32 minThumbLength      = 24.0f;
    };

    struct UIInputFieldStyle
    {
        UIBoxStyle normal  { UIColor::FromHex(0x16161EFF), UIColor::FromHex(0x3A3A4CFF), 1.0f, 4.0f };
        UIBoxStyle focused { UIColor::FromHex(0x1B1B26FF), UIColor::FromHex(0x4488DDFF), 1.5f, 4.0f };
        UITextStyle text        { UIColor::FromHex(0xF0F0F5FF), "default", 15.0f, false, false, UIHorizontalAlignment::Left };
        UITextStyle placeholder { UIColor::FromHex(0x6E6E82FF), "default", 15.0f, false, true,  UIHorizontalAlignment::Left };
        UIColor cursorColor = UIColor::FromHex(0x66AAFFFF);
        f32 cursorWidth     = 1.5f;
        UIPadding padding{ 8.0f, 6.0f };
    };

    struct UIImageStyle
    {
        UIColor tint         = UIColor::White();
        f32 cornerRadius     = 0.0f;
        f32 borderWidth      = 0.0f;
        UIColor borderColor  = UIColor::Clear();
    };
}
