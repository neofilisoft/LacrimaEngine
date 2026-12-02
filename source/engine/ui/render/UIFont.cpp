// Copyright Neofilisoft. All Rights Reserved.
#include "ui/render/UIFont.h"

#include "core/filesystem/FileSystem.h"
#include "core/logging/Logger.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb_truetype.h>

#include <algorithm>
#include <cstring>

namespace lacrima::ui
{
    namespace
    {
        u32 DecodeUtf8(std::string_view text, usize& index)
        {
            const u8 c0 = static_cast<u8>(text[index]);
            if (c0 < 0x80)
            {
                ++index;
                return c0;
            }
            if ((c0 & 0xE0) == 0xC0 && index + 1 < text.size())
            {
                const u32 cp = ((c0 & 0x1F) << 6) | (static_cast<u8>(text[index + 1]) & 0x3F);
                index += 2;
                return cp;
            }
            if ((c0 & 0xF0) == 0xE0 && index + 2 < text.size())
            {
                const u32 cp = ((c0 & 0x0F) << 12) |
                               ((static_cast<u8>(text[index + 1]) & 0x3F) << 6) |
                               (static_cast<u8>(text[index + 2]) & 0x3F);
                index += 3;
                return cp;
            }
            if ((c0 & 0xF8) == 0xF0 && index + 3 < text.size())
            {
                const u32 cp = ((c0 & 0x07) << 18) |
                               ((static_cast<u8>(text[index + 1]) & 0x3F) << 12) |
                               ((static_cast<u8>(text[index + 2]) & 0x3F) << 6) |
                               (static_cast<u8>(text[index + 3]) & 0x3F);
                index += 4;
                return cp;
            }
            ++index;
            return 0xFFFD;
        }
    }

    bool UIFont::LoadFromFile(const std::string& path, f32 pixelHeight)
    {
        Shutdown();

        auto fileBytes = FileSystem::Get().ReadEntireFile(path);
        if (!fileBytes.has_value() || fileBytes->empty())
        {
            LACRIMA_LOG_ERROR(LogCategory::Renderer, "UIFont: failed to read font file {}", path);
            return false;
        }

        m_fontFileData = std::move(*fileBytes);
        m_pixelHeight  = std::max(4.0f, pixelHeight);

        stbtt_fontinfo fontInfo{};
        if (!stbtt_InitFont(&fontInfo, m_fontFileData.data(), stbtt_GetFontOffsetForIndex(m_fontFileData.data(), 0)))
        {
            LACRIMA_LOG_ERROR(LogCategory::Renderer, "UIFont: invalid TTF font {}", path);
            Shutdown();
            return false;
        }

        m_scale = stbtt_ScaleForPixelHeight(&fontInfo, m_pixelHeight);

        int ascent = 0, descent = 0, lineGap = 0;
        stbtt_GetFontVMetrics(&fontInfo, &ascent, &descent, &lineGap);
        m_ascent     = static_cast<f32>(ascent) * m_scale;
        m_descent    = static_cast<f32>(descent) * m_scale;
        m_lineHeight = static_cast<f32>(ascent - descent + lineGap) * m_scale;

        for (u32 dim = 512; dim <= 4096; dim *= 2)
        {
            if (BakeAtlas(dim))
            {
                LACRIMA_LOG_INFO(LogCategory::Renderer, "UIFont: baked {} ({}px) into {}x{} atlas", path, m_pixelHeight, m_atlasWidth, m_atlasHeight);
                return true;
            }
        }

        LACRIMA_LOG_ERROR(LogCategory::Renderer, "UIFont: font {} exceeded max 4096x4096 atlas", path);
        Shutdown();
        return false;
    }

    bool UIFont::BakeAtlas(u32 atlasDim)
    {
        stbtt_fontinfo fontInfo{};
        stbtt_InitFont(&fontInfo, m_fontFileData.data(), stbtt_GetFontOffsetForIndex(m_fontFileData.data(), 0));

        m_atlasWidth  = atlasDim;
        m_atlasHeight = atlasDim;
        m_atlasPixels.assign(static_cast<usize>(atlasDim) * atlasDim * 4, 0);
        m_glyphs.clear();

        // Bake ASCII printable [32..126] and Latin-1 Supplement [160..255].
        std::vector<u32> codepoints;
        codepoints.reserve(192);
        for (u32 cp = 32; cp <= 126; ++cp) codepoints.push_back(cp);
        for (u32 cp = 160; cp <= 255; ++cp) codepoints.push_back(cp);

        constexpr u32 kPadding = 2;
        u32 penX = kPadding;
        u32 penY = kPadding;
        u32 rowHeight = 0;

        for (u32 cp : codepoints)
        {
            int advWidth = 0, leftBearing = 0;
            stbtt_GetCodepointHMetrics(&fontInfo, static_cast<int>(cp), &advWidth, &leftBearing);

            int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
            stbtt_GetCodepointBitmapBox(&fontInfo, static_cast<int>(cp), m_scale, m_scale, &x0, &y0, &x1, &y1);

            const u32 gw = static_cast<u32>(std::max(0, x1 - x0));
            const u32 gh = static_cast<u32>(std::max(0, y1 - y0));

            if (penX + gw + kPadding > atlasDim)
            {
                penX = kPadding;
                penY += rowHeight + kPadding;
                rowHeight = 0;
            }
            if (penY + gh + kPadding > atlasDim)
            {
                return false;
            }

            if (gw > 0 && gh > 0)
            {
                std::vector<u8> bitmap(static_cast<usize>(gw) * gh, 0);
                stbtt_MakeCodepointBitmap(&fontInfo, bitmap.data(), static_cast<int>(gw), static_cast<int>(gh), static_cast<int>(gw), m_scale, m_scale, static_cast<int>(cp));

                for (u32 py = 0; py < gh; ++py)
                {
                    for (u32 px = 0; px < gw; ++px)
                    {
                        const u8 alpha = bitmap[static_cast<usize>(py) * gw + px];
                        const usize dstIdx = (static_cast<usize>(penY + py) * atlasDim + (penX + px)) * 4;
                        m_atlasPixels[dstIdx + 0] = 255;
                        m_atlasPixels[dstIdx + 1] = 255;
                        m_atlasPixels[dstIdx + 2] = 255;
                        m_atlasPixels[dstIdx + 3] = alpha;
                    }
                }
            }

            UIGlyphMetrics metrics{};
            metrics.advanceX = static_cast<f32>(advWidth) * m_scale;
            metrics.bearingX = static_cast<f32>(x0);
            metrics.bearingY = static_cast<f32>(y0);
            metrics.width    = static_cast<f32>(gw);
            metrics.height   = static_cast<f32>(gh);
            metrics.u0 = static_cast<f32>(penX) / static_cast<f32>(atlasDim);
            metrics.v0 = static_cast<f32>(penY) / static_cast<f32>(atlasDim);
            metrics.u1 = static_cast<f32>(penX + gw) / static_cast<f32>(atlasDim);
            metrics.v1 = static_cast<f32>(penY + gh) / static_cast<f32>(atlasDim);

            m_glyphs[cp] = metrics;

            penX += gw + kPadding;
            rowHeight = std::max(rowHeight, gh);
        }

        return true;
    }

    void UIFont::Shutdown()
    {
        m_fontFileData.clear();
        m_atlasPixels.clear();
        m_glyphs.clear();
        m_atlasWidth  = 0;
        m_atlasHeight = 0;
    }

    const UIGlyphMetrics* UIFont::GetGlyph(u32 codepoint) const
    {
        auto it = m_glyphs.find(codepoint);
        if (it != m_glyphs.end()) return &it->second;
        auto fallback = m_glyphs.find(static_cast<u32>('?'));
        return fallback != m_glyphs.end() ? &fallback->second : nullptr;
    }

    f32 UIFont::GetKerning(u32 cp1, u32 cp2) const
    {
        if (m_fontFileData.empty()) return 0.0f;
        stbtt_fontinfo fontInfo{};
        stbtt_InitFont(&fontInfo, m_fontFileData.data(), stbtt_GetFontOffsetForIndex(m_fontFileData.data(), 0));
        return static_cast<f32>(stbtt_GetCodepointKernAdvance(&fontInfo, static_cast<int>(cp1), static_cast<int>(cp2))) * m_scale;
    }

    f32 UIFont::MeasureTextWidth(std::string_view text) const
    {
        f32 width = 0.0f;
        u32 prevCp = 0;
        usize i = 0;
        while (i < text.size())
        {
            const u32 cp = DecodeUtf8(text, i);
            if (cp == '\n') break;
            if (prevCp != 0) width += GetKerning(prevCp, cp);
            if (const UIGlyphMetrics* g = GetGlyph(cp))
            {
                width += g->advanceX;
            }
            prevCp = cp;
        }
        return width;
    }

    UIVector2 UIFont::MeasureText(std::string_view text, f32 maxWidth) const
    {
        if (text.empty()) return { 0.0f, m_lineHeight };

        f32 maxLineWidth = 0.0f;
        f32 currentLineWidth = 0.0f;
        u32 lineCount = 1;
        u32 prevCp = 0;

        usize i = 0;
        while (i < text.size())
        {
            const u32 cp = DecodeUtf8(text, i);
            if (cp == '\n')
            {
                maxLineWidth = std::max(maxLineWidth, currentLineWidth);
                currentLineWidth = 0.0f;
                ++lineCount;
                prevCp = 0;
                continue;
            }

            f32 adv = 0.0f;
            if (prevCp != 0) adv += GetKerning(prevCp, cp);
            if (const UIGlyphMetrics* g = GetGlyph(cp)) adv += g->advanceX;

            if (maxWidth > 0.0f && currentLineWidth > 0.0f && (currentLineWidth + adv) > maxWidth)
            {
                maxLineWidth = std::max(maxLineWidth, currentLineWidth);
                currentLineWidth = adv;
                ++lineCount;
            }
            else
            {
                currentLineWidth += adv;
            }
            prevCp = cp;
        }

        maxLineWidth = std::max(maxLineWidth, currentLineWidth);
        return { maxLineWidth, static_cast<f32>(lineCount) * m_lineHeight };
    }
}
