// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/config/Config.h"
#include "ui/style/UIStyle.h"

#include <string>
#include <unordered_map>

namespace lacrima::ui
{
    class UITheme
    {
    public:
        static UITheme& Get();

        // Loads theme definitions from an INI file.
        // Sections follow `[widget_type.style_class]`, e.g. `[button.inventory_slot]`.
        bool LoadFromFile(const std::string& path);

        const UIBoxStyle& GetBoxStyle(const std::string& styleClass = "default") const;
        const UIButtonStyle& GetButtonStyle(const std::string& styleClass = "default") const;
        const UITextStyle& GetTextStyle(const std::string& styleClass = "default") const;
        const UIProgressBarStyle& GetProgressBarStyle(const std::string& styleClass = "default") const;
        const UIScrollBarStyle& GetScrollBarStyle(const std::string& styleClass = "default") const;
        const UIInputFieldStyle& GetInputFieldStyle(const std::string& styleClass = "default") const;
        const UIImageStyle& GetImageStyle(const std::string& styleClass = "default") const;

        void RegisterBoxStyle(const std::string& styleClass, const UIBoxStyle& style);
        void RegisterButtonStyle(const std::string& styleClass, const UIButtonStyle& style);
        void RegisterTextStyle(const std::string& styleClass, const UITextStyle& style);
        void RegisterProgressBarStyle(const std::string& styleClass, const UIProgressBarStyle& style);
        void RegisterScrollBarStyle(const std::string& styleClass, const UIScrollBarStyle& style);
        void RegisterInputFieldStyle(const std::string& styleClass, const UIInputFieldStyle& style);
        void RegisterImageStyle(const std::string& styleClass, const UIImageStyle& style);

        void SetDefaultFont(const std::string& fontFamily, f32 fontSize);

    private:
        UITheme();

        void InitBuiltInDefaults();

        std::unordered_map<std::string, UIBoxStyle>         m_boxStyles;
        std::unordered_map<std::string, UIButtonStyle>      m_buttonStyles;
        std::unordered_map<std::string, UITextStyle>        m_textStyles;
        std::unordered_map<std::string, UIProgressBarStyle> m_progressBarStyles;
        std::unordered_map<std::string, UIScrollBarStyle>   m_scrollBarStyles;
        std::unordered_map<std::string, UIInputFieldStyle>  m_inputFieldStyles;
        std::unordered_map<std::string, UIImageStyle>       m_imageStyles;
    };
}
