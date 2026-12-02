// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "ui/core/UITypes.h"

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace lacrima::ui
{
    struct UIGlyphMetrics
    {
        f32 advanceX = 0.0f;
        f32 bearingX = 0.0f;
        f32 bearingY = 0.0f;
        f32 width    = 0.0f;
        f32 height   = 0.0f;
        f32 u0 = 0.0f, v0 = 0.0f;
        f32 u1 = 0.0f, v1 = 0.0f;
    };

    class UIFont
    {
    public:
        bool LoadFromFile(const std::string& path, f32 pixelHeight);
        void Shutdown();

        const UIGlyphMetrics* GetGlyph(u32 codepoint) const;
        f32 GetKerning(u32 cp1, u32 cp2) const;

        f32 GetPixelHeight() const { return m_pixelHeight; }
        f32 GetLineHeight() const { return m_lineHeight; }
        f32 GetAscent() const { return m_ascent; }
        f32 GetDescent() const { return m_descent; }

        f32 MeasureTextWidth(std::string_view text) const;
        UIVector2 MeasureText(std::string_view text, f32 maxWidth = 0.0f) const;

        const u8* GetAtlasData() const { return m_atlasPixels.data(); }
        u32 GetAtlasWidth() const { return m_atlasWidth; }
        u32 GetAtlasHeight() const { return m_atlasHeight; }
        bool IsLoaded() const { return !m_glyphs.empty(); }

    private:
        bool BakeAtlas(u32 atlasDim);

        std::vector<u8> m_fontFileData;
        std::vector<u8> m_atlasPixels; // RGBA8 atlas for crisp alpha sampling
        u32 m_atlasWidth  = 0;
        u32 m_atlasHeight = 0;
        f32 m_pixelHeight = 16.0f;
        f32 m_lineHeight  = 18.0f;
        f32 m_ascent      = 12.0f;
        f32 m_descent     = -4.0f;
        f32 m_scale       = 1.0f;
        std::unordered_map<u32, UIGlyphMetrics> m_glyphs;
    };
}
