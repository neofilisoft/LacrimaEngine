// Copyright Neofilisoft. All Rights Reserved.
#pragma once

#include "core/platform/Types.h"
#include "core/math/Math.h"
#include "renderer/vulkan/VulkanBuffer.h"
#include <vulkan/vulkan.h>

namespace lacrima::renderer
{
    class VulkanContext;
    class VulkanDescriptorPool;
    class GPUTexture;

    struct alignas(16) MaterialParametersGPU
    {
        Vec4 baseColorTint{1.0f, 1.0f, 1.0f, 1.0f};
        Vec4 emissiveAndMetallic{0.0f, 0.0f, 0.0f, 1.0f};
        Vec4 roughnessAoNormal{1.0f, 1.0f, 1.0f, 0.0f};
    };
    static_assert(sizeof(MaterialParametersGPU) == 48, "MaterialParametersGPU must match std140 layout");

    // A simple material representation.
    // Binds up to 5 GPUTextures for a PBR material to Descriptor Set 1.
    class VulkanMaterial
    {
    public:
        VulkanMaterial() = default;
        ~VulkanMaterial() = default;

        // Creates a descriptor set layout for 5 combined image samplers
        static bool CreateDescriptorSetLayout(VulkanContext& ctx, VkDescriptorSetLayout& outLayout);

        // Initializes the material by allocating a descriptor set and updating it with the textures
        bool Initialize(VulkanContext& ctx, 
                        VulkanDescriptorPool& pool, 
                        VkDescriptorSetLayout layout, 
                        const GPUTexture& albedo,
                        const GPUTexture& normal,
                        const GPUTexture& metallicRoughness,
                        const GPUTexture& ao,
                        const GPUTexture& emissive);

        void Shutdown(VulkanContext& ctx);
        bool SetParameters(VulkanContext& ctx, const MaterialParametersGPU& parameters);
        const MaterialParametersGPU& Parameters() const { return m_parameters; }

        VkDescriptorSet GetDescriptorSet() const { return m_descriptorSet; }
        bool IsInitialized() const { return m_descriptorSet != VK_NULL_HANDLE; }

    private:
        VkDescriptorSet m_descriptorSet = VK_NULL_HANDLE;
        VulkanBuffer m_parameterBuffer;
        MaterialParametersGPU m_parameters{};
    };
}


