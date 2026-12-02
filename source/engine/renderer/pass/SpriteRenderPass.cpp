// Copyright Neofilisoft. All Rights Reserved.
#include "renderer/pass/SpriteRenderPass.h"
#include "renderer/vulkan/VulkanContext.h"
#include "renderer/vulkan/VulkanMaterial.h"
#include "core/logging/Logger.h"
#include "core/filesystem/FileSystem.h"
#include "core/math/Math.h"

namespace lacrima::renderer
{
    // Matches push constant definition in agent_quad.vert
    struct SpritePushConstants
    {
        float worldPos[2];   // 8 bytes  (world X, world Z)
        float size[2];       // 8 bytes  (full world size)
        float color[4];      // 16 bytes
        float uvOffset[2];   // 8 bytes
        float uvScale[2];    // 8 bytes
    };

    SpriteRenderPass::SpriteRenderPass()
        : RenderPass("SpriteRenderPass")
    {
    }

    bool SpriteRenderPass::Initialize(VulkanContext& ctx, 
                                      VkRenderPass renderPass, 
                                      VkDescriptorSetLayout uboLayout, 
                                      VkDescriptorSetLayout materialLayout)
    {
        const std::string vertPath = FileSystem::GetEngineAssetDir() + "/agent_quad_vert.asset";
        const std::string fragPath = FileSystem::GetEngineAssetDir() + "/agent_quad_frag.asset";

        if (!m_vertShader.InitializeFromCookedFile(ctx, vertPath))
        {
            LACRIMA_LOG_ERROR(lacrima::LogCategory::Renderer, "SpriteRenderPass: failed to load vert shader '{}'", vertPath);
            return false;
        }
            
        if (!m_fragShader.InitializeFromCookedFile(ctx, fragPath))
        {
            LACRIMA_LOG_ERROR(lacrima::LogCategory::Renderer, "SpriteRenderPass: failed to load frag shader '{}'", fragPath);
            return false;
        }

        VkDescriptorSetLayout layouts[] = { uboLayout, materialLayout };
        
        VkPushConstantRange pushConstantRange{};
        pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        pushConstantRange.offset     = 0;
        pushConstantRange.size       = sizeof(SpritePushConstants);

        VulkanPipeline::Config config{};
        config.renderPass = renderPass;
        config.vertShader = &m_vertShader;
        config.fragShader = &m_fragShader;
        config.pDescriptorSetLayouts = layouts;
        config.descriptorSetLayoutCount = 2;
        config.pPushConstantRanges = &pushConstantRange;
        config.pushConstantRangeCount = 1;
        config.enableDepthTest = false;
        config.enableAlphaBlend = true;

        if (!m_pipeline.Initialize(ctx, config))
        {
            LACRIMA_LOG_ERROR(lacrima::LogCategory::Renderer, "SpriteRenderPass: failed to initialize VulkanPipeline");
            return false;
        }

        return true;
    }

    void SpriteRenderPass::Shutdown(VulkanContext& ctx)
    {
        m_pipeline.Shutdown(ctx);
        m_fragShader.Shutdown(ctx);
        m_vertShader.Shutdown(ctx);
    }

    void SpriteRenderPass::SetupFrame(VkExtent2D extent, 
                                      VkDescriptorSet globalUboSet, 
                                      const VulkanMaterial* material, 
                                      const std::vector<RenderProxy>* proxies)
    {
        m_extent = extent;
        m_globalUboSet = globalUboSet;
        m_material = material;
        m_proxies = proxies;
    }

    void SpriteRenderPass::Execute(VkCommandBuffer cmd)
    {
        if (!m_pipeline.IsInitialized() || !m_proxies || !m_material || !m_material->IsInitialized())
        {
            static bool s_logged = false;
            if (!s_logged)
            {
                s_logged = true;
                LACRIMA_LOG_ERROR(lacrima::LogCategory::Renderer,
                    "SpriteRenderPass::Execute skipped: pipeline={} proxies={} material={}",
                    m_pipeline.IsInitialized(), m_proxies != nullptr,
                    m_material != nullptr && m_material->IsInitialized());
            }
            return;
        }

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline.Handle());

        VkViewport viewport{};
        viewport.x        = 0.0f;
        viewport.y        = 0.0f;
        viewport.width    = static_cast<float>(m_extent.width);
        viewport.height   = static_cast<float>(m_extent.height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        vkCmdSetViewport(cmd, 0, 1, &viewport);

        VkRect2D scissor{};
        scissor.offset = {0, 0};
        scissor.extent = m_extent;
        vkCmdSetScissor(cmd, 0, 1, &scissor);

        VkDescriptorSet sets[] = { m_globalUboSet, m_material->GetDescriptorSet() };
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline.Layout(), 0, 2, sets, 0, nullptr);

        for (const auto& proxy : *m_proxies)
        {
            // Only Sprite2D proxies are drawn here; meshes go through MeshRenderPass.
            if (!proxy.isSprite2D)
                continue;

            SpritePushConstants pc{};
            pc.worldPos[0] = proxy.positionX;
            pc.worldPos[1] = proxy.positionZ; // Map 3D XZ to the ground plane
            pc.size[0]     = proxy.scaleX;
            pc.size[1]     = proxy.scaleY;
            pc.color[0]    = proxy.spriteTintR;
            pc.color[1]    = proxy.spriteTintG;
            pc.color[2]    = proxy.spriteTintB;
            pc.color[3]    = proxy.spriteTintA;
            pc.uvOffset[0] = proxy.spriteU;
            pc.uvOffset[1] = proxy.spriteV;
            pc.uvScale[0]  = proxy.spriteWidth;
            pc.uvScale[1]  = proxy.spriteHeight;

            vkCmdPushConstants(cmd, m_pipeline.Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SpritePushConstants), &pc);
            vkCmdDraw(cmd, 6, 1, 0, 0);
        }
    }
}

