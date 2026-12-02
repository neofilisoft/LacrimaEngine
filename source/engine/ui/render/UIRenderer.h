// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "renderer/resource/GPUTexture.h"
#include "renderer/vulkan/VulkanBuffer.h"
#include "renderer/vulkan/VulkanDescriptorPool.h"
#include "renderer/vulkan/VulkanPipeline.h"
#include "renderer/vulkan/VulkanShader.h"
#include "ui/core/UITypes.h"
#include "ui/render/UIFont.h"
#include "ui/render/UIVertex.h"

#include <vulkan/vulkan.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace lacrima::renderer
{
    class VulkanContext;
    class VulkanMemoryAllocator;
}

namespace lacrima::ui
{
    class UIRenderer
    {
    public:
        static constexpr u32 kMaxVertices = 65536;
        static constexpr u32 kMaxIndices  = kMaxVertices * 6 / 4;

        UIRenderer() = default;
        ~UIRenderer() = default;

        UIRenderer(const UIRenderer&)            = delete;
        UIRenderer& operator=(const UIRenderer&) = delete;

        bool Initialize(renderer::VulkanContext& ctx,
                        renderer::VulkanMemoryAllocator& allocator,
                        VkRenderPass renderPass);
        void Shutdown(renderer::VulkanContext& ctx,
                      renderer::VulkanMemoryAllocator& allocator);

        void BeginFrame(u32 screenWidth, u32 screenHeight);

        void DrawRect(const UIRect& rect, const UIColor& color);
        void DrawRoundedRect(const UIRect& rect, const UIColor& color, f32 cornerRadius);
        void DrawBorderedRect(const UIRect& rect,
                              const UIColor& fillColor,
                              const UIColor& borderColor,
                              f32 borderWidth,
                              f32 cornerRadius);

        void DrawImage(const UIRect& rect, VkDescriptorSet texture, const UIColor& tint = UIColor::White());
        void DrawImageUV(const UIRect& rect,
                         VkDescriptorSet texture,
                         f32 u0, f32 v0, f32 u1, f32 v1,
                         const UIColor& tint = UIColor::White());

        void DrawText(const std::string& text,
                      const UIVector2& position,
                      const UIFont& font,
                      const UIColor& color,
                      f32 maxWidth = 0.0f);

        void DrawTextCentered(const std::string& text,
                              const UIRect& bounds,
                              const UIFont& font,
                              const UIColor& color);

        void PushScissor(const UIRect& rect);
        void PopScissor();

        void Flush(VkCommandBuffer cmd);

        bool LoadFont(renderer::VulkanContext& ctx,
                      renderer::VulkanMemoryAllocator& allocator,
                      const std::string& name,
                      const std::string& path,
                      f32 pixelHeight);
        const UIFont* GetFont(const std::string& name) const;
        const UIFont* GetDefaultFont() const;

    private:
        struct DrawBatch
        {
            u32 firstIndex     = 0;
            u32 indexCount     = 0;
            VkDescriptorSet texture = VK_NULL_HANDLE;
            bool hasTexture    = false;
            VkRect2D scissor{};
        };

        struct FontResource
        {
            UIFont font;
            renderer::GPUTexture atlasTexture;
            VkDescriptorSet descriptorSet = VK_NULL_HANDLE;
        };

        void EmitQuad(const UIRect& rect,
                      const UIColor& color,
                      f32 u0, f32 v0, f32 u1, f32 v1,
                      f32 cornerRadius,
                      f32 borderWidth,
                      VkDescriptorSet texture,
                      bool hasTexture);

        VkRect2D CurrentScissor() const;

        renderer::VulkanShader         m_vertShader;
        renderer::VulkanShader         m_fragShader;
        renderer::VulkanPipeline       m_pipeline;
        renderer::VulkanDescriptorPool m_descriptorPool;
        VkDescriptorSetLayout          m_textureLayout = VK_NULL_HANDLE;

        renderer::VulkanBuffer         m_vertexBuffer;
        renderer::VulkanBuffer         m_indexBuffer;

        renderer::GPUTexture           m_whiteTexture;
        VkDescriptorSet                m_whiteDescriptorSet = VK_NULL_HANDLE;

        std::unordered_map<std::string, std::unique_ptr<FontResource>> m_fonts;
        std::unordered_map<const UIFont*, VkDescriptorSet>             m_fontDescriptors;
        std::string m_defaultFontName;

        std::vector<UIVertex>  m_vertices;
        std::vector<u32>       m_indices;
        std::vector<DrawBatch> m_batches;
        std::vector<UIRect>    m_scissorStack;

        u32 m_screenWidth  = 1280;
        u32 m_screenHeight = 720;
        bool m_initialized = false;
    };
}
