// Copyright Neofilisoft. All Rights Reserved.
#include "TestFramework.h"
#include "renderer/vulkan/VulkanContext.h"
#include "renderer/vulkan/VulkanShader.h"
#include "renderer/sdl/SDLWindow.h"
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace lacrima::test
{
    DT_TEST(Vulkan_TriangleDXCCompileAndLoad)
    {
        // 1. Write an HLSL shader that draws an RGB triangle
        const char* hlslSource = R"(
struct VSOutput {
    float4 pos : SV_Position;
    float3 color : COLOR;
};

VSOutput VSMain(uint vertexId : SV_VertexID) {
    VSOutput output;
    if (vertexId == 0) {
        output.pos = float4(0.0, -0.5, 0.0, 1.0);
        output.color = float3(1.0, 0.0, 0.0);
    } else if (vertexId == 1) {
        output.pos = float4(0.5, 0.5, 0.0, 1.0);
        output.color = float3(0.0, 1.0, 0.0);
    } else {
        output.pos = float4(-0.5, 0.5, 0.0, 1.0);
        output.color = float3(0.0, 0.0, 1.0);
    }
    return output;
}

float4 PSMain(VSOutput input) : SV_Target {
    return float4(input.color, 1.0);
}
)";
        
        {
            std::ofstream out("triangle.hlsl");
            out << hlslSource;
        }

        // 2. Compile to SPIR-V using DXC
        int compileResultVS = std::system("dxc -T vs_6_0 -E VSMain -spirv -Fo triangle_vert.spv triangle.hlsl");
        int compileResultPS = std::system("dxc -T ps_6_0 -E PSMain -spirv -Fo triangle_frag.spv triangle.hlsl");
        renderer::SDLWindow window;
        bool initSuccess = window.Initialize("Triangle Test", 800, 600);
        DT_EXPECT_TRUE(initSuccess);
        
        if (!initSuccess) {
            return;
        }

        std::vector<const char*> instanceExtensions = window.GetRequiredInstanceExtensions();
        std::vector<const char*> deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

        renderer::VulkanContext::CreateInfo ci;
        ci.instanceExtensions = instanceExtensions;
        ci.deviceExtensions = deviceExtensions;
        ci.enableValidation = false;
        
        renderer::VulkanContext context;
        initSuccess = context.InitializeInstance(ci);
        
        VkSurfaceKHR surface = VK_NULL_HANDLE;
        if (initSuccess)
        {
            surface = window.CreateSurface(context.Instance());
            if (surface != VK_NULL_HANDLE)
            {
                initSuccess = context.InitializeDevice(surface, deviceExtensions);
            }
            else
            {
                initSuccess = false;
            }
        }

        if (!initSuccess)
        {
            // If headless init fails due to CI lack of Vulkan support, just pass and warn
            std::cout << "Skipping shader load: No Vulkan GPU available." << std::endl;
            return;
        }

        // 4. Load the compiled SPIR-V shaders into the engine's VulkanShader abstraction
        renderer::VulkanShader vertShader;
        bool vertLoaded = vertShader.InitializeFromFile(context, "triangle_vert.spv");
        DT_EXPECT_TRUE(vertLoaded);

        renderer::VulkanShader fragShader;
        bool fragLoaded = fragShader.InitializeFromFile(context, "triangle_frag.spv");
        DT_EXPECT_TRUE(fragLoaded);

        // Cleanup
        vertShader.Shutdown(context);
        fragShader.Shutdown(context);
        
        if (surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(context.Instance(), surface, nullptr);
        }
        context.Shutdown();
        window.Shutdown();

        // Clean up temporary files generated during test
        std::remove("triangle.hlsl");
        std::remove("triangle_vert.spv");
        std::remove("triangle_frag.spv");
    }
}

