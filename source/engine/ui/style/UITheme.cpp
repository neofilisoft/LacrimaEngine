// Copyright Neofilisoft. All Rights Reserved.
#include "ui/style/UITheme.h"

#include "core/logging/Logger.h"

#include <cstdlib>

namespace lacrima::ui
{
    namespace
    {
        bool TryGetString(const ConfigLayer& layer, const std::string& sec, const std::string& key, std::string& out)
        {
            if (const ConfigValue* v = layer.Find(sec, key))
            {
                if (const auto* s = std::get_if<std::string>(v)) { out = *s; return true; }
            }
            return false;
        }

        bool TryGetFloat(const ConfigLayer& layer, const std::string& sec, const std::string& key, f32& out)
        {
            if (const ConfigValue* v = layer.Find(sec, key))
            {
                if (const auto* d = std::get_if<f64>(v)) { out = static_cast<f32>(*d); return true; }
                if (const auto* i = std::get_if<i64>(v)) { out = static_cast<f32>(*i); return true; }
            }
            return false;
        }

        bool TryGetBool(const ConfigLayer& layer, const std::string& sec, const std::string& key, bool& out)
        {
            if (const ConfigValue* v = layer.Find(sec, key))
            {
                if (const auto* b = std::get_if<bool>(v)) { out = *b; return true; }
            }
            return false;
        }

        bool TryGetColor(const ConfigLayer& layer, const std::string& sec, const std::string& key, UIColor& out)
        {
            std::string hex;
            if (!TryGetString(layer, sec, key, hex)) return false;

            if (hex.rfind("0x", 0) == 0 || hex.rfind("0X", 0) == 0) hex = hex.substr(2);
            else if (!hex.empty() && hex[0] == '#') hex = hex.substr(1);

            if (hex.size() != 6 && hex.size() != 8) return false;
            const u32 val = static_cast<u32>(std::strtoul(hex.c_str(), nullptr, 16));
            out = UIColor::FromHex(val, hex.size() == 8);
            return true;
        }

        template <typename MapT>
        const typename MapT::mapped_type& LookupWithFallback(const MapT& map, const std::string& key)
        {
            if (!key.empty())
            {
                auto it = map.find(key);
                if (it != map.end()) return it->second;
            }
            auto defIt = map.find("default");
            if (defIt != map.end()) return defIt->second;

            static const typename MapT::mapped_type fallback{};
            return fallback;
        }
    }

    UITheme& UITheme::Get()
    {
        static UITheme instance;
        return instance;
    }

    UITheme::UITheme()
    {
        InitBuiltInDefaults();
    }

    void UITheme::InitBuiltInDefaults()
    {
        // Engine built-in defaults, overridden by theme INI files loaded via LoadFromFile().
        m_boxStyles["default"]         = UIBoxStyle{};
        m_buttonStyles["default"]      = UIButtonStyle{};
        m_textStyles["default"]        = UITextStyle{};
        m_progressBarStyles["default"] = UIProgressBarStyle{};
        m_scrollBarStyles["default"]   = UIScrollBarStyle{};
        m_inputFieldStyles["default"]  = UIInputFieldStyle{};
        m_imageStyles["default"]       = UIImageStyle{};
    }

    bool UITheme::LoadFromFile(const std::string& path)
    {
        ConfigLayer layer;
        if (!layer.LoadFromFile(path))
        {
            LACRIMA_LOG_ERROR(LogCategory::Renderer, "UITheme: failed to load theme file {}", path);
            return false;
        }

        for (const std::string& section : layer.GetSectionNames())
        {
            const usize dotPos = section.find('.');
            const std::string type = dotPos == std::string::npos ? section : section.substr(0, dotPos);
            const std::string cls  = dotPos == std::string::npos ? "default" : section.substr(dotPos + 1);

            if (type == "box" || type == "panel")
            {
                UIBoxStyle style = GetBoxStyle(cls);
                TryGetColor(layer, section, "background_color", style.backgroundColor);
                TryGetColor(layer, section, "border_color", style.borderColor);
                TryGetFloat(layer, section, "border_width", style.borderWidth);
                TryGetFloat(layer, section, "corner_radius", style.cornerRadius);
                m_boxStyles[cls] = style;
            }
            else if (type == "button")
            {
                UIButtonStyle style = GetButtonStyle(cls);
                TryGetColor(layer, section, "background_color", style.normal.backgroundColor);
                TryGetColor(layer, section, "border_color", style.normal.borderColor);
                TryGetFloat(layer, section, "border_width", style.normal.borderWidth);
                TryGetFloat(layer, section, "corner_radius", style.normal.cornerRadius);
                TryGetColor(layer, section, "hover_background_color", style.hovered.backgroundColor);
                TryGetColor(layer, section, "hover_border_color", style.hovered.borderColor);
                TryGetColor(layer, section, "pressed_background_color", style.pressed.backgroundColor);
                TryGetColor(layer, section, "disabled_background_color", style.disabled.backgroundColor);
                TryGetColor(layer, section, "text_color", style.textNormal.color);
                TryGetFloat(layer, section, "font_size", style.textNormal.fontSize);
                TryGetString(layer, section, "font_family", style.textNormal.fontFamily);
                style.hovered.cornerRadius = style.normal.cornerRadius;
                style.pressed.cornerRadius = style.normal.cornerRadius;
                style.disabled.cornerRadius = style.normal.cornerRadius;
                style.textHovered.fontSize = style.textNormal.fontSize;
                style.textPressed.fontSize = style.textNormal.fontSize;
                style.textDisabled.fontSize = style.textNormal.fontSize;
                m_buttonStyles[cls] = style;
            }
            else if (type == "text")
            {
                UITextStyle style = GetTextStyle(cls);
                TryGetColor(layer, section, "color", style.color);
                TryGetString(layer, section, "font_family", style.fontFamily);
                TryGetFloat(layer, section, "font_size", style.fontSize);
                TryGetBool(layer, section, "bold", style.bold);
                TryGetBool(layer, section, "italic", style.italic);
                m_textStyles[cls] = style;
            }
            else if (type == "progressbar")
            {
                UIProgressBarStyle style = GetProgressBarStyle(cls);
                TryGetColor(layer, section, "background_color", style.background.backgroundColor);
                TryGetColor(layer, section, "border_color", style.background.borderColor);
                TryGetColor(layer, section, "fill_color", style.fillColor);
                TryGetColor(layer, section, "fill_color_mid", style.fillColorMid);
                TryGetColor(layer, section, "fill_color_low", style.fillColorLow);
                TryGetFloat(layer, section, "low_threshold", style.lowThreshold);
                TryGetFloat(layer, section, "mid_threshold", style.midThreshold);
                TryGetFloat(layer, section, "height", style.height);
                TryGetFloat(layer, section, "corner_radius", style.cornerRadius);
                m_progressBarStyles[cls] = style;
            }
            else if (type == "scrollbar")
            {
                UIScrollBarStyle style = GetScrollBarStyle(cls);
                TryGetColor(layer, section, "track_color", style.track.backgroundColor);
                TryGetColor(layer, section, "thumb_color", style.thumb.backgroundColor);
                TryGetColor(layer, section, "thumb_hover_color", style.thumbHovered.backgroundColor);
                TryGetFloat(layer, section, "width", style.width);
                TryGetFloat(layer, section, "min_thumb_length", style.minThumbLength);
                m_scrollBarStyles[cls] = style;
            }
            else if (type == "inputfield")
            {
                UIInputFieldStyle style = GetInputFieldStyle(cls);
                TryGetColor(layer, section, "background_color", style.normal.backgroundColor);
                TryGetColor(layer, section, "border_color", style.normal.borderColor);
                TryGetColor(layer, section, "focused_border_color", style.focused.borderColor);
                TryGetColor(layer, section, "text_color", style.text.color);
                TryGetColor(layer, section, "placeholder_color", style.placeholder.color);
                TryGetColor(layer, section, "cursor_color", style.cursorColor);
                TryGetFloat(layer, section, "font_size", style.text.fontSize);
                style.placeholder.fontSize = style.text.fontSize;
                m_inputFieldStyles[cls] = style;
            }
            else if (type == "image")
            {
                UIImageStyle style = GetImageStyle(cls);
                TryGetColor(layer, section, "tint", style.tint);
                TryGetFloat(layer, section, "corner_radius", style.cornerRadius);
                TryGetFloat(layer, section, "border_width", style.borderWidth);
                TryGetColor(layer, section, "border_color", style.borderColor);
                m_imageStyles[cls] = style;
            }
        }

        LACRIMA_LOG_INFO(LogCategory::Renderer, "UITheme: loaded theme from {}", path);
        return true;
    }

    const UIBoxStyle& UITheme::GetBoxStyle(const std::string& styleClass) const
    {
        return LookupWithFallback(m_boxStyles, styleClass);
    }

    const UIButtonStyle& UITheme::GetButtonStyle(const std::string& styleClass) const
    {
        return LookupWithFallback(m_buttonStyles, styleClass);
    }

    const UITextStyle& UITheme::GetTextStyle(const std::string& styleClass) const
    {
        return LookupWithFallback(m_textStyles, styleClass);
    }

    const UIProgressBarStyle& UITheme::GetProgressBarStyle(const std::string& styleClass) const
    {
        return LookupWithFallback(m_progressBarStyles, styleClass);
    }

    const UIScrollBarStyle& UITheme::GetScrollBarStyle(const std::string& styleClass) const
    {
        return LookupWithFallback(m_scrollBarStyles, styleClass);
    }

    const UIInputFieldStyle& UITheme::GetInputFieldStyle(const std::string& styleClass) const
    {
        return LookupWithFallback(m_inputFieldStyles, styleClass);
    }

    const UIImageStyle& UITheme::GetImageStyle(const std::string& styleClass) const
    {
        return LookupWithFallback(m_imageStyles, styleClass);
    }

    void UITheme::RegisterBoxStyle(const std::string& styleClass, const UIBoxStyle& style) { m_boxStyles[styleClass] = style; }
    void UITheme::RegisterButtonStyle(const std::string& styleClass, const UIButtonStyle& style) { m_buttonStyles[styleClass] = style; }
    void UITheme::RegisterTextStyle(const std::string& styleClass, const UITextStyle& style) { m_textStyles[styleClass] = style; }
    void UITheme::RegisterProgressBarStyle(const std::string& styleClass, const UIProgressBarStyle& style) { m_progressBarStyles[styleClass] = style; }
    void UITheme::RegisterScrollBarStyle(const std::string& styleClass, const UIScrollBarStyle& style) { m_scrollBarStyles[styleClass] = style; }
    void UITheme::RegisterInputFieldStyle(const std::string& styleClass, const UIInputFieldStyle& style) { m_inputFieldStyles[styleClass] = style; }
    void UITheme::RegisterImageStyle(const std::string& styleClass, const UIImageStyle& style) { m_imageStyles[styleClass] = style; }

    void UITheme::SetDefaultFont(const std::string& fontFamily, f32 fontSize)
    {
        for (auto& [k, s] : m_textStyles)
        {
            s.fontFamily = fontFamily;
            s.fontSize   = fontSize;
        }
        for (auto& [k, b] : m_buttonStyles)
        {
            b.textNormal.fontFamily   = fontFamily;
            b.textHovered.fontFamily  = fontFamily;
            b.textPressed.fontFamily  = fontFamily;
            b.textDisabled.fontFamily = fontFamily;
            b.textNormal.fontSize     = fontSize;
            b.textHovered.fontSize    = fontSize;
            b.textPressed.fontSize    = fontSize;
            b.textDisabled.fontSize   = fontSize;
        }
        for (auto& [k, f] : m_inputFieldStyles)
        {
            f.text.fontFamily        = fontFamily;
            f.placeholder.fontFamily = fontFamily;
            f.text.fontSize          = fontSize;
            f.placeholder.fontSize   = fontSize;
        }
    }
}
