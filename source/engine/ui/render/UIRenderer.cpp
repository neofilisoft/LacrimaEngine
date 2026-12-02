// Copyright Neofilisoft. All Rights Reserved.
#include "ui/render/UIRenderer.h"

#include "core/logging/Logger.h"
#include "renderer/vulkan/VulkanContext.h"
#include "renderer/vulkan/VulkanMemoryAllocator.h"
#include "ui/render/shaders/UIShaders.h"

#include <algorithm>
#include <cstring>

namespace lacrima::ui
{
    namespace
    {
        struct UIPushConstants
        {
            f32 screenWidth;
            f32 screenHeight;
            u32 hasTexture;
            u32 padding;
        };

        u32 DecodeUtf8Char(std::string_view text, usize& index)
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

    bool UIRenderer::Initialize(renderer::VulkanContext& ctx,
                                renderer::VulkanMemoryAllocator& allocator,
                                VkRenderPass renderPass)
    {
        if (m_initialized) return true;

        // 1. Descriptor set layout for texture sampler (set = 0, binding = 0)
        VkDescriptorSetLayoutBinding samplerBinding{};
        samplerBinding.binding            = 0;
        samplerBinding.descriptorCount    = 1;
        samplerBinding.descriptorType     = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        samplerBinding.stageFlags         = VK_SHADER_STAGE_FRAGMENT_BIT;
        samplerBinding.pImmutableSamplers = nullptr;

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings    = &samplerBinding;

        if (vkCreateDescriptorSetLayout(ctx.Device(), &layoutInfo, nullptr, &m_textureLayout) != VK_SUCCESS)
        {
            LACRIMA_LOG_ERROR(LogCategory::Renderer, "UIRenderer: failed to create descriptor set layout");
            return false;
        }

        // 2. Descriptor pool (room for fonts + dynamic images)
        if (!m_descriptorPool.Initialize(ctx, 128, 0, 128))
        {
            Shutdown(ctx, allocator);
            return false;
        }

        // 3. Shaders from compiled SPIR-V bytecode
        if (!m_vertShader.InitializeFromMemory(ctx, kUIVertShaderSPV, sizeof(kUIVertShaderSPV)) ||
            !m_fragShader.InitializeFromMemory(ctx, kUIFragShaderSPV, sizeof(kUIFragShaderSPV)))
        {
            LACRIMA_LOG_ERROR(LogCategory::Renderer, "UIRenderer: failed to create UI shader modules");
            Shutdown(ctx, allocator);
            return false;
        }

        // 4. Graphics pipeline
        const auto bindingDesc = UIVertex::GetBindingDescription();
        const auto attrDescs   = UIVertex::GetAttributeDescriptions();

        VkPushConstantRange pushRange{};
        pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        pushRange.offset     = 0;
        pushRange.size       = sizeof(UIPushConstants);

        renderer::VulkanPipeline::Config pipeCfg{};
        pipeCfg.renderPass             = renderPass;
        pipeCfg.vertShader             = &m_vertShader;
        pipeCfg.fragShader             = &m_fragShader;
        pipeCfg.pDescriptorSetLayouts  = &m_textureLayout;
        pipeCfg.descriptorSetLayoutCount = 1;
        pipeCfg.pPushConstantRanges    = &pushRange;
        pipeCfg.pushConstantRangeCount = 1;
        pipeCfg.enableDepthTest        = false;
        pipeCfg.enableAlphaBlend       = true;
        pipeCfg.pVertexBindings        = &bindingDesc;
        pipeCfg.vertexBindingCount     = 1;
        pipeCfg.pVertexAttributes      = attrDescs.data();
        pipeCfg.vertexAttributeCount   = static_cast<u32>(attrDescs.size());

        if (!m_pipeline.Initialize(ctx, pipeCfg))
        {
            LACRIMA_LOG_ERROR(LogCategory::Renderer, "UIRenderer: failed to initialize VulkanPipeline");
            Shutdown(ctx, allocator);
            return false;
        }

        // 5. Dynamic host-visible vertex & index buffers
        const VkDeviceSize vbSize = sizeof(UIVertex) * kMaxVertices;
        const VkDeviceSize ibSize = sizeof(u32) * kMaxIndices;

        if (!m_vertexBuffer.Initialize(ctx, vbSize,
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) ||
            !m_indexBuffer.Initialize(ctx, ibSize,
                VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
        {
            LACRIMA_LOG_ERROR(LogCategory::Renderer, "UIRenderer: failed to create dynamic vertex/index buffers");
            Shutdown(ctx, allocator);
            return false;
        }

        // 6. 1x1 white fallback texture so descriptor set 0 is always bound cleanly
        const u8 whitePixel[4] = { 255, 255, 255, 255 };
        if (!m_whiteTexture.LoadFromMemory(ctx, allocator, whitePixel, 1, 1, VK_FORMAT_R8G8B8A8_UNORM, true))
        {
            LACRIMA_LOG_ERROR(LogCategory::Renderer, "UIRenderer: failed to create white fallback texture");
            Shutdown(ctx, allocator);
            return false;
        }

        if (!m_descriptorPool.AllocateDescriptorSet(ctx, m_textureLayout, m_whiteDescriptorSet))
        {
            Shutdown(ctx, allocator);
            return false;
        }

        VkDescriptorImageInfo imgInfo{};
        imgInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imgInfo.imageView   = m_whiteTexture.GetImageView();
        imgInfo.sampler     = m_whiteTexture.GetSampler();

        VkWriteDescriptorSet write{};
        write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet          = m_whiteDescriptorSet;
        write.dstBinding      = 0;
        write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.descriptorCount = 1;
        write.pImageInfo      = &imgInfo;
        vkUpdateDescriptorSets(ctx.Device(), 1, &write, 0, nullptr);

        m_initialized = true;
        LACRIMA_LOG_INFO(LogCategory::Renderer, "UIRenderer: initialized");
        return true;
    }

    void UIRenderer::Shutdown(renderer::VulkanContext& ctx, renderer::VulkanMemoryAllocator& allocator)
    {
        if (ctx.Device() != VK_NULL_HANDLE)
        {
            vkDeviceWaitIdle(ctx.Device());
        }

        for (auto& [name, res] : m_fonts)
        {
            if (res)
            {
                res->atlasTexture.Shutdown(ctx, allocator);
                res->font.Shutdown();
            }
        }
        m_fonts.clear();
        m_fontDescriptors.clear();
        m_defaultFontName.clear();

        m_whiteTexture.Shutdown(ctx, allocator);
        m_vertexBuffer.Shutdown(ctx);
        m_indexBuffer.Shutdown(ctx);
        m_pipeline.Shutdown(ctx);
        m_vertShader.Shutdown(ctx);
        m_fragShader.Shutdown(ctx);
        m_descriptorPool.Shutdown(ctx);

        if (m_textureLayout != VK_NULL_HANDLE && ctx.Device() != VK_NULL_HANDLE)
        {
            vkDestroyDescriptorSetLayout(ctx.Device(), m_textureLayout, nullptr);
            m_textureLayout = VK_NULL_HANDLE;
        }

        m_initialized = false;
    }

    void UIRenderer::BeginFrame(u32 screenWidth, u32 screenHeight)
    {
        m_screenWidth  = std::max<u32>(1, screenWidth);
        m_screenHeight = std::max<u32>(1, screenHeight);
        m_vertices.clear();
        m_indices.clear();
        m_batches.clear();
        m_scissorStack.clear();
    }

    VkRect2D UIRenderer::CurrentScissor() const
    {
        if (m_scissorStack.empty())
        {
            return { { 0, 0 }, { m_screenWidth, m_screenHeight } };
        }
        const UIRect& r = m_scissorStack.back();
        const i32 x = std::max(0, static_cast<i32>(r.x));
        const i32 y = std::max(0, static_cast<i32>(r.y));
        const u32 w = static_cast<u32>(std::max(0.0f, r.width));
        const u32 h = static_cast<u32>(std::max(0.0f, r.height));
        return { { x, y }, { w, h } };
    }

    void UIRenderer::PushScissor(const UIRect& rect)
    {
        if (m_scissorStack.empty())
        {
            m_scissorStack.push_back(rect);
        }
        else
        {
            m_scissorStack.push_back(m_scissorStack.back().Intersected(rect));
        }
    }

    void UIRenderer::PopScissor()
    {
        if (!m_scissorStack.empty())
        {
            m_scissorStack.pop_back();
        }
    }

    void UIRenderer::EmitQuad(const UIRect& rect,
                              const UIColor& color,
                              f32 u0, f32 v0, f32 u1, f32 v1,
                              f32 cornerRadius,
                              f32 borderWidth,
                              VkDescriptorSet texture,
                              bool hasTexture)
    {
        if (rect.width <= 0.0f || rect.height <= 0.0f || color.a <= 0.001f) return;
        if (m_vertices.size() + 4 > kMaxVertices || m_indices.size() + 6 > kMaxIndices) return;

        const VkDescriptorSet boundTex = (hasTexture && texture != VK_NULL_HANDLE) ? texture : m_whiteDescriptorSet;
        const VkRect2D scissor = CurrentScissor();

        const bool canMerge = !m_batches.empty() &&
                              m_batches.back().texture == boundTex &&
                              m_batches.back().hasTexture == hasTexture &&
                              m_batches.back().scissor.offset.x == scissor.offset.x &&
                              m_batches.back().scissor.offset.y == scissor.offset.y &&
                              m_batches.back().scissor.extent.width == scissor.extent.width &&
                              m_batches.back().scissor.extent.height == scissor.extent.height;

        if (!canMerge)
        {
            DrawBatch batch{};
            batch.firstIndex = static_cast<u32>(m_indices.size());
            batch.indexCount = 0;
            batch.texture    = boundTex;
            batch.hasTexture = hasTexture;
            batch.scissor    = scissor;
            m_batches.push_back(batch);
        }

        const u32 baseVertex = static_cast<u32>(m_vertices.size());
        const f32 halfW = rect.width * 0.5f;
        const f32 halfH = rect.height * 0.5f;
        const f32 clampedRadius = std::min(cornerRadius, std::min(halfW, halfH));

        const f32 x0 = rect.x;
        const f32 y0 = rect.y;
        const f32 x1 = rect.x + rect.width;
        const f32 y1 = rect.y + rect.height;

        m_vertices.push_back({ { x0, y0 }, { u0, v0 }, { color.r, color.g, color.b, color.a }, { -halfW, -halfH, halfW, halfH }, { clampedRadius, borderWidth } });
        m_vertices.push_back({ { x1, y0 }, { u1, v0 }, { color.r, color.g, color.b, color.a }, {  halfW, -halfH, halfW, halfH }, { clampedRadius, borderWidth } });
        m_vertices.push_back({ { x1, y1 }, { u1, v1 }, { color.r, color.g, color.b, color.a }, {  halfW,  halfH, halfW, halfH }, { clampedRadius, borderWidth } });
        m_vertices.push_back({ { x0, y1 }, { u0, v1 }, { color.r, color.g, color.b, color.a }, { -halfW,  halfH, halfW, halfH }, { clampedRadius, borderWidth } });

        m_indices.push_back(baseVertex + 0);
        m_indices.push_back(baseVertex + 1);
        m_indices.push_back(baseVertex + 2);
        m_indices.push_back(baseVertex + 0);
        m_indices.push_back(baseVertex + 2);
        m_indices.push_back(baseVertex + 3);

        m_batches.back().indexCount += 6;
    }

    void UIRenderer::DrawRect(const UIRect& rect, const UIColor& color)
    {
        EmitQuad(rect, color, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, VK_NULL_HANDLE, false);
    }

    void UIRenderer::DrawRoundedRect(const UIRect& rect, const UIColor& color, f32 cornerRadius)
    {
        EmitQuad(rect, color, 0.0f, 0.0f, 1.0f, 1.0f, cornerRadius, 0.0f, VK_NULL_HANDLE, false);
    }

    void UIRenderer::DrawBorderedRect(const UIRect& rect,
                                      const UIColor& fillColor,
                                      const UIColor& borderColor,
                                      f32 borderWidth,
                                      f32 cornerRadius)
    {
        if (borderWidth > 0.0f && borderColor.a > 0.001f)
        {
            EmitQuad(rect, borderColor, 0.0f, 0.0f, 1.0f, 1.0f, cornerRadius, 0.0f, VK_NULL_HANDLE, false);
            const UIRect inner = {
                rect.x + borderWidth,
                rect.y + borderWidth,
                std::max(0.0f, rect.width - borderWidth * 2.0f),
                std::max(0.0f, rect.height - borderWidth * 2.0f)
            };
            const f32 innerRadius = std::max(0.0f, cornerRadius - borderWidth);
            EmitQuad(inner, fillColor, 0.0f, 0.0f, 1.0f, 1.0f, innerRadius, 0.0f, VK_NULL_HANDLE, false);
        }
        else
        {
            EmitQuad(rect, fillColor, 0.0f, 0.0f, 1.0f, 1.0f, cornerRadius, 0.0f, VK_NULL_HANDLE, false);
        }
    }

    void UIRenderer::DrawImage(const UIRect& rect, VkDescriptorSet texture, const UIColor& tint)
    {
        DrawImageUV(rect, texture, 0.0f, 0.0f, 1.0f, 1.0f, tint);
    }

    void UIRenderer::DrawImageUV(const UIRect& rect,
                                 VkDescriptorSet texture,
                                 f32 u0, f32 v0, f32 u1, f32 v1,
                                 const UIColor& tint)
    {
        EmitQuad(rect, tint, u0, v0, u1, v1, 0.0f, 0.0f, texture, texture != VK_NULL_HANDLE);
    }

    void UIRenderer::DrawText(const std::string& text,
                              const UIVector2& position,
                              const UIFont& font,
                              const UIColor& color,
                              f32 maxWidth)
    {
        if (text.empty() || !font.IsLoaded()) return;

        auto descIt = m_fontDescriptors.find(&font);
        if (descIt == m_fontDescriptors.end()) return;
        const VkDescriptorSet fontTex = descIt->second;

        f32 cursorX = position.x;
        f32 cursorY = position.y + font.GetAscent();
        u32 prevCp = 0;

        usize i = 0;
        while (i < text.size())
        {
            const u32 cp = DecodeUtf8Char(text, i);
            if (cp == '\n')
            {
                cursorX = position.x;
                cursorY += font.GetLineHeight();
                prevCp = 0;
                continue;
            }

            if (prevCp != 0)
            {
                cursorX += font.GetKerning(prevCp, cp);
            }

            const UIGlyphMetrics* g = font.GetGlyph(cp);
            if (!g)
            {
                prevCp = cp;
                continue;
            }

            if (maxWidth > 0.0f && cursorX > position.x && (cursorX - position.x + g->advanceX) > maxWidth)
            {
                cursorX = position.x;
                cursorY += font.GetLineHeight();
            }

            if (g->width > 0.0f && g->height > 0.0f)
            {
                const UIRect glyphRect = {
                    cursorX + g->bearingX,
                    cursorY + g->bearingY,
                    g->width,
                    g->height
                };
                EmitQuad(glyphRect, color, g->u0, g->v0, g->u1, g->v1, 0.0f, 0.0f, fontTex, true);
            }

            cursorX += g->advanceX;
            prevCp = cp;
        }
    }

    void UIRenderer::DrawTextCentered(const std::string& text,
                                      const UIRect& bounds,
                                      const UIFont& font,
                                      const UIColor& color)
    {
        if (text.empty() || !font.IsLoaded()) return;
        const UIVector2 size = font.MeasureText(text, bounds.width);
        const UIVector2 pos = {
            bounds.x + std::max(0.0f, (bounds.width - size.x) * 0.5f),
            bounds.y + std::max(0.0f, (bounds.height - size.y) * 0.5f)
        };
        DrawText(text, pos, font, color, bounds.width);
    }

    void UIRenderer::Flush(VkCommandBuffer cmd)
    {
        if (!m_initialized || m_batches.empty() || m_vertices.empty() || m_indices.empty()) return;

        if (void* vbDst = m_vertexBuffer.Mapped())
        {
            std::memcpy(vbDst, m_vertices.data(), sizeof(UIVertex) * m_vertices.size());
        }
        if (void* ibDst = m_indexBuffer.Mapped())
        {
            std::memcpy(ibDst, m_indices.data(), sizeof(u32) * m_indices.size());
        }

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline.Handle());

        VkViewport viewport{};
        viewport.x        = 0.0f;
        viewport.y        = 0.0f;
        viewport.width    = static_cast<f32>(m_screenWidth);
        viewport.height   = static_cast<f32>(m_screenHeight);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        vkCmdSetViewport(cmd, 0, 1, &viewport);

        const VkBuffer vb = m_vertexBuffer.Handle();
        const VkDeviceSize offset = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &vb, &offset);
        vkCmdBindIndexBuffer(cmd, m_indexBuffer.Handle(), 0, VK_INDEX_TYPE_UINT32);

        for (const auto& batch : m_batches)
        {
            vkCmdSetScissor(cmd, 0, 1, &batch.scissor);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline.Layout(),
                                    0, 1, &batch.texture, 0, nullptr);

            UIPushConstants pc{};
            pc.screenWidth  = static_cast<f32>(m_screenWidth);
            pc.screenHeight = static_cast<f32>(m_screenHeight);
            pc.hasTexture   = batch.hasTexture ? 1u : 0u;
            vkCmdPushConstants(cmd, m_pipeline.Layout(),
                               VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                               0, sizeof(UIPushConstants), &pc);

            vkCmdDrawIndexed(cmd, batch.indexCount, 1, batch.firstIndex, 0, 0);
        }
    }

    bool UIRenderer::LoadFont(renderer::VulkanContext& ctx,
                              renderer::VulkanMemoryAllocator& allocator,
                              const std::string& name,
                              const std::string& path,
                              f32 pixelHeight)
    {
        auto res = std::make_unique<FontResource>();
        if (!res->font.LoadFromFile(path, pixelHeight))
        {
            return false;
        }

        if (!res->atlasTexture.LoadFromMemory(ctx, allocator,
                                              res->font.GetAtlasData(),
                                              res->font.GetAtlasWidth(),
                                              res->font.GetAtlasHeight(),
                                              VK_FORMAT_R8G8B8A8_UNORM, false))
        {
            return false;
        }

        if (!m_descriptorPool.AllocateDescriptorSet(ctx, m_textureLayout, res->descriptorSet))
        {
            res->atlasTexture.Shutdown(ctx, allocator);
            return false;
        }

        VkDescriptorImageInfo imgInfo{};
        imgInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imgInfo.imageView   = res->atlasTexture.GetImageView();
        imgInfo.sampler     = res->atlasTexture.GetSampler();

        VkWriteDescriptorSet write{};
        write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet          = res->descriptorSet;
        write.dstBinding      = 0;
        write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.descriptorCount = 1;
        write.pImageInfo      = &imgInfo;
        vkUpdateDescriptorSets(ctx.Device(), 1, &write, 0, nullptr);

        m_fontDescriptors[&res->font] = res->descriptorSet;
        if (m_defaultFontName.empty())
        {
            m_defaultFontName = name;
        }
        m_fonts[name] = std::move(res);
        return true;
    }

    const UIFont* UIRenderer::GetFont(const std::string& name) const
    {
        auto it = m_fonts.find(name);
        if (it != m_fonts.end() && it->second) return &it->second->font;
        return GetDefaultFont();
    }

    const UIFont* UIRenderer::GetDefaultFont() const
    {
        if (m_defaultFontName.empty()) return nullptr;
        auto it = m_fonts.find(m_defaultFontName);
        return (it != m_fonts.end() && it->second) ? &it->second->font : nullptr;
    }
}
