// Copyright Neofilisoft. All Rights Reserved.
// cornell_viewer.cpp - Real-time Cornell Box Test Scene Viewer for Lacrima Engine

#include "renderer/vulkan/VulkanContext.h"
#include "renderer/vulkan/VulkanSwapchain.h"
#include "renderer/vulkan/VulkanRenderPass.h"
#include "renderer/vulkan/VulkanCommandPool.h"
#include "renderer/vulkan/VulkanSync.h"
#include "renderer/vulkan/VulkanMemoryAllocator.h"
#include "renderer/vulkan/VulkanBuffer.h"
#include "renderer/vulkan/VulkanShader.h"
#include "renderer/vulkan/VulkanPipeline.h"
#include "renderer/vulkan/VulkanGlobalUniforms.h"
#include "renderer/resource/GPUMesh.h"
#include "renderer/resource/ModelLoader.h"
#include "renderer/pass/CSMShadowPass.h"
#include "renderer/sdl/SDLWindow.h"
#include "core/logging/Logger.h"
#include "core/filesystem/FileSystem.h"
#include "core/math/Math.h"

#include <vulkan/vulkan.h>
#include <SDL3/SDL.h>
#include <stb_image_write.h>

#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <cmath>
#include <chrono>
#include <memory>
#include <fstream>
#include <filesystem>

using namespace lacrima;
using namespace lacrima::renderer;

struct PushConstants
{
    float model[16];
    float color[4];
};

static VkShaderModule CreateShaderModule(VkDevice device, const std::string& path)
{
    std::ifstream file(path, std::ios::ate | std::ios::binary);
    if (!file.is_open())
    {
        std::cerr << "Failed to open shader file: " << path << std::endl;
        return VK_NULL_HANDLE;
    }
    size_t fileSize = (size_t)file.tellg();
    std::vector<char> buffer(fileSize);
    file.seekg(0);
    file.read(buffer.data(), fileSize);
    file.close();

    VkShaderModuleCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = buffer.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(buffer.data());

    VkShaderModule shaderModule = VK_NULL_HANDLE;
    if (vkCreateShaderModule(device, &createInfo, nullptr, &shaderModule) != VK_SUCCESS)
    {
        std::cerr << "Failed to create shader module for: " << path << std::endl;
        return VK_NULL_HANDLE;
    }
    return shaderModule;
}

static bool UploadSubMesh(VulkanContext& ctx,
                          const VulkanMemoryAllocator& allocator,
                          const std::vector<Vertex>& vertices,
                          const std::vector<uint32_t>& indices,
                          GPUMesh& outMesh)
{
    VkDeviceSize vSize = vertices.size() * sizeof(Vertex);
    VkDeviceSize iSize = indices.size() * sizeof(uint32_t);

    if (!outMesh.Initialize(ctx, allocator, vSize, iSize)) return false;

    VulkanBuffer staging;
    if (!staging.Initialize(ctx, vSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
        return false;
    staging.CopyData(ctx, vertices.data(), vSize);

    VkCommandBuffer cmd = ctx.BeginOneTimeCommands();
    VkBufferCopy region{};
    region.size = vSize;
    vkCmdCopyBuffer(cmd, staging.Handle(), outMesh.GetVertexBuffer(), 1, &region);
    ctx.EndOneTimeCommands(cmd);
    staging.Shutdown(ctx);

    if (iSize > 0)
    {
        VulkanBuffer iStaging;
        if (!iStaging.Initialize(ctx, iSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
            return false;
        iStaging.CopyData(ctx, indices.data(), iSize);

        cmd = ctx.BeginOneTimeCommands();
        region.size = iSize;
        vkCmdCopyBuffer(cmd, iStaging.Handle(), outMesh.GetIndexBuffer(), 1, &region);
        ctx.EndOneTimeCommands(cmd);
        iStaging.Shutdown(ctx);
    }

    struct GPUMeshHacker {
        VkBuffer vb;
        VkDeviceMemory vm;
        VkBuffer ib;
        VkDeviceMemory im;
        u32 indexCount;
    };
    reinterpret_cast<GPUMeshHacker*>(&outMesh)->indexCount = static_cast<u32>(indices.size());

    return true;
}

struct CornellSubMesh
{
    std::unique_ptr<GPUMesh> mesh;
    std::string name;
    Vec4 color{1.0f, 1.0f, 1.0f, 1.0f};
    bool isLight = false;
    uint32_t indexCount = 0;
};

int main(int argc, char* argv[])
{
    bool screenshotMode = false;
    for (int i = 1; i < argc; ++i)
    {
        if (std::string(argv[i]) == "--screenshot")
            screenshotMode = true;
    }

    std::cout << "=====================================================" << std::endl;
    std::cout << "  DT Engine - Cornell Box Test Scene Viewer          " << std::endl;
    std::cout << "=====================================================" << std::endl;

    const uint32_t width = 1280;
    const uint32_t height = 720;

    SDLWindow window;
    if (!window.Initialize("DT Engine - Cornell Box Demo", width, height))
    {
        std::cerr << "Failed to initialize SDLWindow." << std::endl;
        return 1;
    }

    std::vector<const char*> instanceExtensions = window.GetRequiredInstanceExtensions();
    std::vector<const char*> deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

    VulkanContext::CreateInfo ci;
    ci.instanceExtensions = instanceExtensions;
    ci.deviceExtensions = deviceExtensions;
    ci.enableValidation = false;

    VulkanContext ctx;
    if (!ctx.InitializeInstance(ci))
    {
        std::cerr << "Failed to initialize Vulkan instance." << std::endl;
        return 1;
    }

    VkSurfaceKHR surface = window.CreateSurface(ctx.Instance());
    if (surface == VK_NULL_HANDLE)
    {
        std::cerr << "Failed to create window surface." << std::endl;
        return 1;
    }

    if (!ctx.InitializeDevice(surface, deviceExtensions))
    {
        std::cerr << "Failed to initialize Vulkan device." << std::endl;
        return 1;
    }

    VkDevice device = ctx.Device();

    // Select swapchain surface format
    VkSurfaceFormatKHR surfaceFormat{};
    u32 formatCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.PhysicalDevice(), surface, &formatCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(ctx.PhysicalDevice(), surface, &formatCount, formats.data());
    
    VkFormat colorFormat = VK_FORMAT_B8G8R8A8_SRGB;
    if (!formats.empty())
    {
        bool found = false;
        for (const auto& fmt : formats)
        {
            if (fmt.format == VK_FORMAT_B8G8R8A8_SRGB)
            {
                colorFormat = fmt.format;
                found = true;
                break;
            }
        }
        if (!found) colorFormat = formats[0].format;
    }

    const VkFormat depthFormat = ctx.FindDepthFormat();

    // Render Pass (Color + Depth)
    VulkanRenderPass renderPass;
    if (!renderPass.Initialize(ctx, colorFormat, depthFormat))
    {
        std::cerr << "Failed to initialize VulkanRenderPass." << std::endl;
        return 1;
    }

    // Swapchain
    VulkanSwapchain swapchain;
    if (!swapchain.Initialize(ctx, surface, renderPass.Handle(), width, height))
    {
        std::cerr << "Failed to initialize swapchain." << std::endl;
        return 1;
    }

    const u32 imageCount = swapchain.ImageCount();

    VulkanCommandPool commandPool;
    if (!commandPool.Initialize(ctx, imageCount))
    {
        std::cerr << "Failed to initialize VulkanCommandPool." << std::endl;
        return 1;
    }

    VulkanSync sync;
    if (!sync.Initialize(ctx, imageCount))
    {
        std::cerr << "Failed to initialize VulkanSync." << std::endl;
        return 1;
    }

    VulkanMemoryAllocator allocator;
    if (!allocator.Initialize(&ctx))
    {
        std::cerr << "Failed to initialize memory allocator." << std::endl;
        return 1;
    }

    // --- Cascaded Shadow Maps (CSM) Pass ---
    CSMShadowPass csmPass;
    if (!csmPass.Initialize(ctx))
    {
        std::cerr << "Failed to initialize CSMShadowPass." << std::endl;
        return 1;
    }

    // --- Load Cornell Box GLB ---
    std::string glbPath = "";
    std::vector<std::string> candidates = {
        "tests/cornell_box-_original.glb",
        "../tests/cornell_box-_original.glb",
        "../../tests/cornell_box-_original.glb",
        "C:/Users/BEST/Desktop/GameEngine/DT/tests/cornell_box-_original.glb"
    };
    for (const auto& c : candidates)
    {
        if (std::filesystem::exists(c))
        {
            glbPath = std::filesystem::canonical(c).string();
            break;
        }
    }
    if (glbPath.empty())
    {
        std::cerr << "Could not locate cornell_box-_original.glb!" << std::endl;
        return 1;
    }
    std::cout << "Loading Cornell Box model from: " << glbPath << std::endl;

    ModelLoader loader;
    CookedModel cookedModel;
    if (!loader.Load(glbPath, cookedModel))
    {
        std::cerr << "Failed to load Cornell Box via ModelLoader." << std::endl;
        return 1;
    }
    std::cout << "Loaded submeshes: " << cookedModel.subMeshes.size() << std::endl;

    // Convert and rotate vertices: Cornell GLB has Blender Z-up: Node 0 matrix rotates X by -90 deg
    std::vector<CornellSubMesh> subMeshes;
    std::vector<Vertex> allShadowVerts;
    std::vector<uint32_t> allShadowIndices;

    for (const auto& sub : cookedModel.subMeshes)
    {
        CornellSubMesh csm;
        csm.name = sub.name;
        csm.mesh = std::make_unique<GPUMesh>();

        // Material Color
        if (sub.materialIndex < cookedModel.materials.size())
        {
            const auto& mat = cookedModel.materials[sub.materialIndex];
            csm.color = Vec4(mat.baseColorFactor[0], mat.baseColorFactor[1], mat.baseColorFactor[2], mat.baseColorFactor[3]);
        }

        std::string lowerName = sub.name;
        for (char& ch : lowerName) ch = (char)::tolower(ch);
        if (lowerName.find("light") != std::string::npos)
        {
            csm.isLight = true;
            csm.color = Vec4(1.0f, 1.0f, 1.0f, 1.0f);
        }

        // Apply Z-up to Y-up node rotation directly so normals and coordinates are canonical
        std::vector<Vertex> rotatedVerts = sub.vertices;
        for (auto& v : rotatedVerts)
        {
            float x = v.position[0];
            float y = v.position[1];
            float z = v.position[2];
            v.position[0] = x;
            v.position[1] = z;
            v.position[2] = -y;

            float nx = v.normal[0];
            float ny = v.normal[1];
            float nz = v.normal[2];
            v.normal[0] = nx;
            v.normal[1] = nz;
            v.normal[2] = -ny;

            v.texCoord[0] = 0.5f;
            v.texCoord[1] = 0.5f;

            Vec3 normVec(nx, nz, -ny);
            if (normVec.LengthSq() < 0.001f) normVec = Vec3(0, 1, 0);
            else normVec = normVec.Normalized();

            Vec3 upVec = (std::abs(normVec.y) < 0.9f) ? Vec3(0, 1, 0) : Vec3(1, 0, 0);
            Vec3 tanVec = normVec.Cross(upVec).Normalized();
            v.tangent[0] = tanVec.x;
            v.tangent[1] = tanVec.y;
            v.tangent[2] = tanVec.z;
            v.tangent[3] = 1.0f;
        }

        UploadSubMesh(ctx, allocator, rotatedVerts, sub.indices, *csm.mesh);

        // Add to merged shadow mesh (skip ceiling light patch from casting shadows)
        if (!csm.isLight)
        {
            uint32_t baseIdx = static_cast<uint32_t>(allShadowVerts.size());
            allShadowVerts.insert(allShadowVerts.end(), rotatedVerts.begin(), rotatedVerts.end());
            for (uint32_t idx : sub.indices)
            {
                allShadowIndices.push_back(baseIdx + idx);
            }
        }

        csm.indexCount = static_cast<uint32_t>(sub.indices.size());
        subMeshes.push_back(std::move(csm));
    }

    GPUMesh mergedShadowMesh;
    UploadSubMesh(ctx, allocator, allShadowVerts, allShadowIndices, mergedShadowMesh);
    std::cout << "Created merged shadow mesh (" << allShadowVerts.size() << " verts, " << allShadowIndices.size() << " indices)" << std::endl;

    // --- 1x1 Dummy Textures for PBR Material Set (Set 1) ---
    auto createTexture1x1 = [&](uint8_t r, uint8_t g, uint8_t b, uint8_t a) -> std::pair<VkImage, VkImageView> {
        VkImage img;
        VkDeviceMemory mem;
        VkImageView view;

        VkImageCreateInfo ici{};
        ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ici.imageType = VK_IMAGE_TYPE_2D;
        ici.extent = { 1, 1, 1 };
        ici.mipLevels = 1;
        ici.arrayLayers = 1;
        ici.format = VK_FORMAT_R8G8B8A8_UNORM;
        ici.tiling = VK_IMAGE_TILING_OPTIMAL;
        ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        ici.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        ici.samples = VK_SAMPLE_COUNT_1_BIT;
        vkCreateImage(device, &ici, nullptr, &img);

        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(device, img, &req);
        VkMemoryAllocateInfo mai{};
        mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = ctx.FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        vkAllocateMemory(device, &mai, nullptr, &mem);
        vkBindImageMemory(device, img, mem, 0);

        uint8_t pixel[4] = { r, g, b, a };
        VulkanBuffer stg;
        stg.Initialize(ctx, 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        stg.CopyData(ctx, pixel, 4);

        VkCommandBuffer c = ctx.BeginOneTimeCommands();
        VkImageMemoryBarrier b1{};
        b1.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        b1.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        b1.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b1.image = img;
        b1.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        b1.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b1);

        VkBufferImageCopy bic{};
        bic.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        bic.imageExtent = { 1, 1, 1 };
        vkCmdCopyBufferToImage(c, stg.Handle(), img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bic);

        VkImageMemoryBarrier b2{};
        b2.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        b2.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b2.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        b2.image = img;
        b2.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        b2.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        b2.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &b2);
        ctx.EndOneTimeCommands(c);
        stg.Shutdown(ctx);

        VkImageViewCreateInfo vci{};
        vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vci.image = img;
        vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vci.format = VK_FORMAT_R8G8B8A8_UNORM;
        vci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCreateImageView(device, &vci, nullptr, &view);

        return { img, view };
    };

    auto [albedoImg, albedoView]     = createTexture1x1(255, 255, 255, 255);
    auto [normalImg, normalView]     = createTexture1x1(128, 128, 255, 255);
    auto [mrImg, mrView]             = createTexture1x1(0, 140, 0, 255);
    auto [aoImg, aoView]             = createTexture1x1(255, 255, 255, 255);
    auto [emissiveImg, emissiveView] = createTexture1x1(0, 0, 0, 255);

    VkSampler dummySampler;
    {
        VkSamplerCreateInfo sci{};
        sci.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        sci.magFilter = VK_FILTER_LINEAR;
        sci.minFilter = VK_FILTER_LINEAR;
        sci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        sci.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sci.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        vkCreateSampler(device, &sci, nullptr, &dummySampler);
    }

    // --- Descriptor Set Layouts ---
    VkDescriptorSetLayout globalLayout = VK_NULL_HANDLE;
    {
        VkDescriptorSetLayoutBinding b{};
        b.binding = 0;
        b.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        b.descriptorCount = 1;
        b.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutCreateInfo ci_{};
        ci_.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        ci_.bindingCount = 1;
        ci_.pBindings = &b;
        vkCreateDescriptorSetLayout(device, &ci_, nullptr, &globalLayout);
    }

    VkDescriptorSetLayout materialLayout = VK_NULL_HANDLE;
    {
        VkDescriptorSetLayoutBinding bindings[5]{};
        for (uint32_t i = 0; i < 5; ++i)
        {
            bindings[i].binding = i;
            bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            bindings[i].descriptorCount = 1;
            bindings[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        }
        VkDescriptorSetLayoutCreateInfo ci_{};
        ci_.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        ci_.bindingCount = 5;
        ci_.pBindings = bindings;
        vkCreateDescriptorSetLayout(device, &ci_, nullptr, &materialLayout);
    }

    VkDescriptorSetLayout emptyLayout = VK_NULL_HANDLE;
    {
        VkDescriptorSetLayoutCreateInfo ci_{};
        ci_.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        ci_.bindingCount = 0;
        vkCreateDescriptorSetLayout(device, &ci_, nullptr, &emptyLayout);
    }

    VkDescriptorSetLayout shadowLayout = VK_NULL_HANDLE;
    {
        VkDescriptorSetLayoutBinding b{};
        b.binding = 0;
        b.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        b.descriptorCount = 1;
        b.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutCreateInfo ci_{};
        ci_.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        ci_.bindingCount = 1;
        ci_.pBindings = &b;
        vkCreateDescriptorSetLayout(device, &ci_, nullptr, &shadowLayout);
    }

    // Descriptor Pool & Sets
    VkDescriptorPool descPool = VK_NULL_HANDLE;
    {
        VkDescriptorPoolSize poolSizes[2]{};
        poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        poolSizes[0].descriptorCount = 4;
        poolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSizes[1].descriptorCount = 16;

        VkDescriptorPoolCreateInfo pi{};
        pi.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        pi.maxSets = 8;
        pi.poolSizeCount = 2;
        pi.pPoolSizes = poolSizes;
        vkCreateDescriptorPool(device, &pi, nullptr, &descPool);
    }

    VkDescriptorSet globalSet = VK_NULL_HANDLE;
    VkDescriptorSet matSet    = VK_NULL_HANDLE;
    VkDescriptorSet shadowSet = VK_NULL_HANDLE;

    {
        VkDescriptorSetAllocateInfo ai{};
        ai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        ai.descriptorPool = descPool;
        ai.descriptorSetCount = 1;

        ai.pSetLayouts = &globalLayout;
        vkAllocateDescriptorSets(device, &ai, &globalSet);

        ai.pSetLayouts = &materialLayout;
        vkAllocateDescriptorSets(device, &ai, &matSet);

        ai.pSetLayouts = &shadowLayout;
        vkAllocateDescriptorSets(device, &ai, &shadowSet);
    }

    // Global UBO
    VulkanBuffer globalUBO;
    globalUBO.Initialize(ctx, sizeof(GlobalUniforms), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    {
        VkDescriptorBufferInfo bi{};
        bi.buffer = globalUBO.Handle();
        bi.offset = 0;
        bi.range = sizeof(GlobalUniforms);

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = globalSet;
        write.dstBinding = 0;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        write.pBufferInfo = &bi;
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    }

    {
        VkDescriptorImageInfo imageInfos[5]{};
        VkImageView views[5] = { albedoView, normalView, mrView, aoView, emissiveView };
        for (int i = 0; i < 5; ++i)
        {
            imageInfos[i].sampler = dummySampler;
            imageInfos[i].imageView = views[i];
            imageInfos[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        }

        VkWriteDescriptorSet writes[5]{};
        for (int i = 0; i < 5; ++i)
        {
            writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            writes[i].dstSet = matSet;
            writes[i].dstBinding = i;
            writes[i].descriptorCount = 1;
            writes[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            writes[i].pImageInfo = &imageInfos[i];
        }
        vkUpdateDescriptorSets(device, 5, writes, 0, nullptr);
    }

    {
        VkDescriptorImageInfo csmInfo{};
        csmInfo.sampler = csmPass.GetShadowSampler();
        csmInfo.imageView = csmPass.GetShadowMapArrayView();
        csmInfo.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = shadowSet;
        write.dstBinding = 0;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo = &csmInfo;
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    }

    // --- Pipeline Layout ---
    VkDescriptorSetLayout allSetLayouts[] = { globalLayout, materialLayout, emptyLayout, shadowLayout };

    VkPushConstantRange pcRange{};
    pcRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pcRange.offset = 0;
    pcRange.size = sizeof(PushConstants);

    VkPipelineLayoutCreateInfo plInfo{};
    plInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plInfo.setLayoutCount = 4;
    plInfo.pSetLayouts = allSetLayouts;
    plInfo.pushConstantRangeCount = 1;
    plInfo.pPushConstantRanges = &pcRange;

    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    vkCreatePipelineLayout(device, &plInfo, nullptr, &pipelineLayout);

    // --- Shaders ---
    std::string shadersDir = FileSystem::GetEngineAssetDir() + "/../source/engine/renderer/shaders";
    if (!std::filesystem::exists(shadersDir + "/static_mesh.vert.spv"))
        shadersDir = "source/engine/renderer/shaders";
    if (!std::filesystem::exists(shadersDir + "/static_mesh.vert.spv"))
        shadersDir = "C:/Users/BEST/Desktop/GameEngine/DT/source/engine/renderer/shaders";

    VkShaderModule vertShader = CreateShaderModule(device, shadersDir + "/static_mesh.vert.spv");
    VkShaderModule fragShader = CreateShaderModule(device, shadersDir + "/static_mesh.frag.spv");

    if (vertShader == VK_NULL_HANDLE || fragShader == VK_NULL_HANDLE)
    {
        std::cerr << "Failed to load static_mesh shaders." << std::endl;
        return 1;
    }

    // --- Graphics Pipeline ---
    VkPipeline pipeline = VK_NULL_HANDLE;
    {
        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = vertShader;
        stages[0].pName = "main";

        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = fragShader;
        stages[1].pName = "main";

        VkVertexInputBindingDescription bindingDesc{};
        bindingDesc.binding = 0;
        bindingDesc.stride = sizeof(Vertex);
        bindingDesc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attrDescs[4]{};
        attrDescs[0] = { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, (uint32_t)offsetof(Vertex, position) };
        attrDescs[1] = { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, (uint32_t)offsetof(Vertex, normal) };
        attrDescs[2] = { 2, 0, VK_FORMAT_R32G32_SFLOAT, (uint32_t)offsetof(Vertex, texCoord) };
        attrDescs[3] = { 3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, (uint32_t)offsetof(Vertex, tangent) };

        VkPipelineVertexInputStateCreateInfo vi{};
        vi.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vi.vertexBindingDescriptionCount = 1;
        vi.pVertexBindingDescriptions = &bindingDesc;
        vi.vertexAttributeDescriptionCount = 4;
        vi.pVertexAttributeDescriptions = attrDescs;

        VkPipelineInputAssemblyStateCreateInfo ia{};
        ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkPipelineViewportStateCreateInfo vp{};
        vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        vp.viewportCount = 1;
        vp.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo rs{};
        rs.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rs.polygonMode = VK_POLYGON_MODE_FILL;
        rs.cullMode = VK_CULL_MODE_NONE; // Box interior visible
        rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rs.lineWidth = 1.0f;

        VkPipelineMultisampleStateCreateInfo ms{};
        ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineDepthStencilStateCreateInfo ds{};
        ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        ds.depthTestEnable = VK_TRUE;
        ds.depthWriteEnable = VK_TRUE;
        ds.depthCompareOp = VK_COMPARE_OP_LESS;

        VkPipelineColorBlendAttachmentState cba{};
        cba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        cba.blendEnable = VK_FALSE;

        VkPipelineColorBlendStateCreateInfo cb{};
        cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        cb.attachmentCount = 1;
        cb.pAttachments = &cba;

        VkDynamicState dynStates[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dy{};
        dy.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dy.dynamicStateCount = 2;
        dy.pDynamicStates = dynStates;

        VkGraphicsPipelineCreateInfo pci{};
        pci.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pci.stageCount = 2;
        pci.pStages = stages;
        pci.pVertexInputState = &vi;
        pci.pInputAssemblyState = &ia;
        pci.pViewportState = &vp;
        pci.pRasterizationState = &rs;
        pci.pMultisampleState = &ms;
        pci.pDepthStencilState = &ds;
        pci.pColorBlendState = &cb;
        pci.pDynamicState = &dy;
        pci.layout = pipelineLayout;
        pci.renderPass = renderPass.Handle();

        if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pci, nullptr, &pipeline) != VK_SUCCESS)
        {
            std::cerr << "Failed to create graphics pipeline." << std::endl;
            return 1;
        }
    }

    std::cout << "Vulkan graphics pipeline successfully initialized." << std::endl;

    // --- Dedicated Screenshot Render Target (1280x720) ---
    VkImage shotColorImg = VK_NULL_HANDLE;
    VkDeviceMemory shotColorMem = VK_NULL_HANDLE;
    VkImageView shotColorView = VK_NULL_HANDLE;
    VkFramebuffer shotFramebuffer = VK_NULL_HANDLE;

    {
        VkImageCreateInfo ici{};
        ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ici.imageType = VK_IMAGE_TYPE_2D;
        ici.extent = { width, height, 1 };
        ici.mipLevels = 1;
        ici.arrayLayers = 1;
        ici.format = colorFormat;
        ici.tiling = VK_IMAGE_TILING_OPTIMAL;
        ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        ici.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        ici.samples = VK_SAMPLE_COUNT_1_BIT;
        vkCreateImage(device, &ici, nullptr, &shotColorImg);

        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(device, shotColorImg, &req);
        VkMemoryAllocateInfo mai{};
        mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = ctx.FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        vkAllocateMemory(device, &mai, nullptr, &shotColorMem);
        vkBindImageMemory(device, shotColorImg, shotColorMem, 0);

        VkImageViewCreateInfo vci{};
        vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vci.image = shotColorImg;
        vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vci.format = colorFormat;
        vci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCreateImageView(device, &vci, nullptr, &shotColorView);
    }

    // Depth buffer for screenshot
    VkImage shotDepthImg = VK_NULL_HANDLE;
    VkDeviceMemory shotDepthMem = VK_NULL_HANDLE;
    VkImageView shotDepthView = VK_NULL_HANDLE;
    {
        VkImageCreateInfo ici{};
        ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        ici.imageType = VK_IMAGE_TYPE_2D;
        ici.extent = { width, height, 1 };
        ici.mipLevels = 1;
        ici.arrayLayers = 1;
        ici.format = depthFormat;
        ici.tiling = VK_IMAGE_TILING_OPTIMAL;
        ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        ici.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        ici.samples = VK_SAMPLE_COUNT_1_BIT;
        vkCreateImage(device, &ici, nullptr, &shotDepthImg);

        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(device, shotDepthImg, &req);
        VkMemoryAllocateInfo mai{};
        mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        mai.allocationSize = req.size;
        mai.memoryTypeIndex = ctx.FindMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        vkAllocateMemory(device, &mai, nullptr, &shotDepthMem);
        vkBindImageMemory(device, shotDepthImg, shotDepthMem, 0);

        VkImageViewCreateInfo vci{};
        vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        vci.image = shotDepthImg;
        vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vci.format = depthFormat;
        vci.subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1 };
        vkCreateImageView(device, &vci, nullptr, &shotDepthView);

        VkImageView fbAtts[2] = { shotColorView, shotDepthView };
        VkFramebufferCreateInfo fci{};
        fci.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fci.renderPass = renderPass.Handle();
        fci.attachmentCount = 2;
        fci.pAttachments = fbAtts;
        fci.width = width;
        fci.height = height;
        fci.layers = 1;
        vkCreateFramebuffer(device, &fci, nullptr, &shotFramebuffer);
    }

    // --- Camera Setup ---
    Vec3 camPos(0.0f, 1.25f, 3.25f);
    Vec3 camTarget(0.0f, 0.95f, 0.0f);
    Vec3 camUp(0.0f, 1.0f, 0.0f);

    Mat4 view = Mat4::LookAt(camPos, camTarget, camUp);
    Mat4 proj = Mat4::Perspective(44.0f * (3.14159265f / 180.0f), (float)width / (float)height, 0.1f, 50.0f);
    proj.m[5] = -proj.m[5]; // Flip Y for Vulkan NDC

    // --- Directional Ceiling Light Setup ---
    Vec3 toLight = Vec3(-0.15f, 1.0f, 0.25f).Normalized();
    Vec3 fromLight = -toLight;

    // CSM Frustum Splitter
    CSMFrustumSplitter::Splits splits = CSMFrustumSplitter::ComputeSplits(0.1f, 20.0f, 0.75f);
    Mat4 invVP = (proj * view).Inverted();

    Mat4 lightSpaceMatrices[4];
    for (uint32_t i = 0; i < 4; ++i)
    {
        Vec3 corners[8];
        CSMFrustumSplitter::ExtractFrustumCorners(invVP, splits.cascadeNear[i], splits.cascadeFar[i], 0.1f, 20.0f, corners);
        lightSpaceMatrices[i] = CSMFrustumSplitter::BuildLightSpaceMatrix(toLight, corners, (float)kCSMResolution);
    }
    csmPass.UploadLightSpaceMatrices(ctx, lightSpaceMatrices);

    // Global Uniforms
    GlobalUniforms globals{};
    globals.viewMatrix = view;
    globals.projectionMatrix = proj;
    globals.viewProjectionMatrix = proj * view;
    globals.lightDirection = Vec4(fromLight, 0.0f);
    globals.lightColor = Vec4(1.0f, 0.98f, 0.92f, 3.8f);
    globals.ambientColor = Vec4(0.22f, 0.22f, 0.24f, 1.0f);
    globals.cameraPosition = Vec4(camPos, 1.0f);
    for (int i = 0; i < 4; ++i)
        globals.lightSpaceMatrices[i] = lightSpaceMatrices[i];
    globals.cascadeSplitDepths = Vec4(splits.cascadeFar[0], splits.cascadeFar[1], splits.cascadeFar[2], splits.cascadeFar[3]);

    globalUBO.CopyData(ctx, &globals, sizeof(globals));

    // Shadow proxy for merged Cornell Box
    RenderProxy shadowProxy{};
    shadowProxy.visualId = StringID("cornell_box");
    shadowProxy.scaleX = 100.0f;
    shadowProxy.positionX = 0.0f;
    shadowProxy.positionY = 0.0f;
    shadowProxy.positionZ = 0.0f;
    std::vector<RenderProxy> shadowProxies = { shadowProxy };

    // --- Main Loop ---
    bool running = true;
    uint32_t frameCount = 0;
    const uint32_t captureFrame = 15;

    std::cout << "Rendering frames... (interactive window running)" << std::endl;

    while (running)
    {
        bool resized = false;
        uint32_t nw = 0, nh = 0;
        if (!window.PollEvents(resized, nw, nh))
        {
            running = false;
            break;
        }

        const bool* keys = SDL_GetKeyboardState(nullptr);
        if (keys && keys[SDL_SCANCODE_ESCAPE])
        {
            running = false;
            break;
        }

        uint32_t frameIndex = frameCount % imageCount;
        VkFence fence = sync.InFlightFence(frameIndex);
        vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);

        VkSemaphore imgAvail = sync.ImageAvailableSemaphore(frameIndex);
        uint32_t swapchainIndex = 0;
        VkResult res = vkAcquireNextImageKHR(device, swapchain.Handle(), UINT64_MAX, imgAvail, VK_NULL_HANDLE, &swapchainIndex);
        if (res == VK_ERROR_OUT_OF_DATE_KHR || res == VK_SUBOPTIMAL_KHR)
        {
            continue;
        }
        vkResetFences(device, 1, &fence);

        VkCommandBuffer cmd = commandPool.Buffer(frameIndex);
        vkResetCommandBuffer(cmd, 0);

        VkCommandBufferBeginInfo bi{};
        bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(cmd, &bi);

        // 1. CSM Shadow Pass
        csmPass.RecordShadowCommands(cmd, shadowProxies, mergedShadowMesh);

        // Helper lambda to draw submeshes
        auto drawCornellScene = [&](VkFramebuffer targetFb) {
            VkRenderPassBeginInfo rpi{};
            rpi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
            rpi.renderPass = renderPass.Handle();
            rpi.framebuffer = targetFb;
            rpi.renderArea.offset = { 0, 0 };
            rpi.renderArea.extent = { width, height };

            VkClearValue clearValues[2]{};
            clearValues[0].color = { { 0.28f, 0.28f, 0.33f, 1.0f } }; // Clean dark gray background
            clearValues[1].depthStencil = { 1.0f, 0 };
            rpi.clearValueCount = 2;
            rpi.pClearValues = clearValues;

            vkCmdBeginRenderPass(cmd, &rpi, VK_SUBPASS_CONTENTS_INLINE);

            VkViewport vp{};
            vp.x = 0.0f; vp.y = 0.0f;
            vp.width = (float)width; vp.height = (float)height;
            vp.minDepth = 0.0f; vp.maxDepth = 1.0f;
            vkCmdSetViewport(cmd, 0, 1, &vp);

            VkRect2D sc{};
            sc.offset = { 0, 0 };
            sc.extent = { width, height };
            vkCmdSetScissor(cmd, 0, 1, &sc);

            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);

            VkDescriptorSet sets[] = { globalSet, matSet, VK_NULL_HANDLE, shadowSet };
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 2, sets, 0, nullptr);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 3, 1, &shadowSet, 0, nullptr);

            Mat4 modelIdentity = Mat4::Identity();

            for (const auto& sub : subMeshes)
            {
                if (!sub.mesh || sub.mesh->GetVertexBuffer() == VK_NULL_HANDLE) continue;

                VkBuffer vbufs[] = { sub.mesh->GetVertexBuffer() };
                VkDeviceSize offs[] = { 0 };
                vkCmdBindVertexBuffers(cmd, 0, 1, vbufs, offs);
                vkCmdBindIndexBuffer(cmd, sub.mesh->GetIndexBuffer(), 0, VK_INDEX_TYPE_UINT32);

                PushConstants pc{};
                std::memcpy(pc.model, modelIdentity.m, 16 * sizeof(float));
                pc.color[0] = sub.color.x;
                pc.color[1] = sub.color.y;
                pc.color[2] = sub.color.z;
                pc.color[3] = sub.color.w;

                vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushConstants), &pc);
                vkCmdDrawIndexed(cmd, sub.indexCount, 1, 0, 0, 0);
            }

            vkCmdEndRenderPass(cmd);
        };

        // 2. Main Window Draw
        drawCornellScene(swapchain.Framebuffer(swapchainIndex));

        // 3. Optional Screenshot Render
        VulkanBuffer captureBuffer;
        bool doCapture = (frameCount == captureFrame);

        if (doCapture)
        {
            drawCornellScene(shotFramebuffer);

            VkDeviceSize bufSize = width * height * 4;
            captureBuffer.Initialize(ctx, bufSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

            VkImageMemoryBarrier toSrc{};
            toSrc.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            toSrc.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
            toSrc.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            toSrc.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            toSrc.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            toSrc.image = shotColorImg;
            toSrc.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            toSrc.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
            toSrc.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                                 0, 0, nullptr, 0, nullptr, 1, &toSrc);

            VkBufferImageCopy copyRegion{};
            copyRegion.bufferOffset = 0;
            copyRegion.bufferRowLength = width;
            copyRegion.bufferImageHeight = height;
            copyRegion.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            copyRegion.imageOffset = { 0, 0, 0 };
            copyRegion.imageExtent = { width, height, 1 };
            vkCmdCopyImageToBuffer(cmd, shotColorImg, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, captureBuffer.Handle(), 1, &copyRegion);

            VkImageMemoryBarrier toPresent{};
            toPresent.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            toPresent.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            toPresent.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
            toPresent.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            toPresent.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            toPresent.image = shotColorImg;
            toPresent.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            toPresent.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            toPresent.dstAccessMask = 0;
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                                 0, 0, nullptr, 0, nullptr, 1, &toPresent);
        }

        vkEndCommandBuffer(cmd);

        // Submit
        VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo si{};
        si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        si.waitSemaphoreCount = 1;
        si.pWaitSemaphores = &imgAvail;
        si.pWaitDstStageMask = &waitStage;
        si.commandBufferCount = 1;
        si.pCommandBuffers = &cmd;
        si.signalSemaphoreCount = 1;
        VkSemaphore renderFinished = sync.RenderFinishedSemaphore(frameIndex);
        si.pSignalSemaphores = &renderFinished;

        vkQueueSubmit(ctx.GraphicsQueue(), 1, &si, fence);

        // Present
        VkPresentInfoKHR pi{};
        pi.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &renderFinished;
        VkSwapchainKHR scHandle = swapchain.Handle();
        pi.swapchainCount = 1;
        pi.pSwapchains = &scHandle;
        pi.pImageIndices = &swapchainIndex;
        vkQueuePresentKHR(ctx.PresentQueue(), &pi);

        if (doCapture)
        {
            vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);

            uint8_t* rawData = static_cast<uint8_t*>(captureBuffer.Mapped());
            std::vector<uint8_t> rgba(width * height * 4);
            bool isBGRA = (colorFormat == VK_FORMAT_B8G8R8A8_SRGB || colorFormat == VK_FORMAT_B8G8R8A8_UNORM);
            for (size_t p = 0; p < (size_t)width * height; ++p)
            {
                if (isBGRA)
                {
                    rgba[p * 4 + 0] = rawData[p * 4 + 2]; // R
                    rgba[p * 4 + 1] = rawData[p * 4 + 1]; // G
                    rgba[p * 4 + 2] = rawData[p * 4 + 0]; // B
                    rgba[p * 4 + 3] = rawData[p * 4 + 3]; // A
                }
                else
                {
                    rgba[p * 4 + 0] = rawData[p * 4 + 0];
                    rgba[p * 4 + 1] = rawData[p * 4 + 1];
                    rgba[p * 4 + 2] = rawData[p * 4 + 2];
                    rgba[p * 4 + 3] = rawData[p * 4 + 3];
                }
            }

            stbi_write_png("cornell_rendered.png", width, height, 4, rgba.data(), width * 4);
            std::cout << "\n>>> Screenshot successfully saved to 'cornell_rendered.png'! <<<\n" << std::endl;
            captureBuffer.Shutdown(ctx);

            if (screenshotMode)
            {
                running = false;
            }
        }

        frameCount++;
        if (screenshotMode && frameCount > captureFrame + 2)
        {
            running = false;
        }
    }

    vkDeviceWaitIdle(device);

    std::cout << "Cleaning up resources..." << std::endl;

    vkDestroyFramebuffer(device, shotFramebuffer, nullptr);
    vkDestroyImageView(device, shotDepthView, nullptr);
    vkDestroyImage(device, shotDepthImg, nullptr);
    vkFreeMemory(device, shotDepthMem, nullptr);
    vkDestroyImageView(device, shotColorView, nullptr);
    vkDestroyImage(device, shotColorImg, nullptr);
    vkFreeMemory(device, shotColorMem, nullptr);

    mergedShadowMesh.Shutdown(ctx, allocator);
    for (auto& sm : subMeshes)
    {
        if (sm.mesh) sm.mesh->Shutdown(ctx, allocator);
    }

    vkDestroySampler(device, dummySampler, nullptr);
    vkDestroyImageView(device, albedoView, nullptr);
    vkDestroyImage(device, albedoImg, nullptr);
    vkDestroyImageView(device, normalView, nullptr);
    vkDestroyImage(device, normalImg, nullptr);
    vkDestroyImageView(device, mrView, nullptr);
    vkDestroyImage(device, mrImg, nullptr);
    vkDestroyImageView(device, aoView, nullptr);
    vkDestroyImage(device, aoImg, nullptr);
    vkDestroyImageView(device, emissiveView, nullptr);
    vkDestroyImage(device, emissiveImg, nullptr);

    globalUBO.Shutdown(ctx);
    vkDestroyDescriptorPool(device, descPool, nullptr);
    vkDestroyDescriptorSetLayout(device, globalLayout, nullptr);
    vkDestroyDescriptorSetLayout(device, materialLayout, nullptr);
    vkDestroyDescriptorSetLayout(device, emptyLayout, nullptr);
    vkDestroyDescriptorSetLayout(device, shadowLayout, nullptr);

    vkDestroyPipeline(device, pipeline, nullptr);
    vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
    vkDestroyShaderModule(device, vertShader, nullptr);
    vkDestroyShaderModule(device, fragShader, nullptr);

    csmPass.Shutdown(ctx);
    allocator.Shutdown(&ctx);
    sync.Shutdown(ctx);
    commandPool.Shutdown(ctx);
    swapchain.Shutdown(ctx);
    renderPass.Shutdown(ctx);
    vkDestroySurfaceKHR(ctx.Instance(), surface, nullptr);
    ctx.Shutdown();
    window.Shutdown();

    std::cout << "Cornell Box Test Viewer finished cleanly." << std::endl;
    return 0;
}
