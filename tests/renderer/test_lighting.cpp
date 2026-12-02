// Copyright Neofilisoft. All Rights Reserved.
#include "../core/TestFramework.h"
#include "renderer/lighting/LightingSystem.h"
#include "renderer/vulkan/VulkanContext.h"
#include "renderer/sdl/SDLWindow.h"

using namespace lacrima::renderer;

DT_TEST(LightingSystem_InitAndUpdate)
{
    // Need a window & surface for full Context initialization
    SDLWindow window;
    DT_EXPECT_TRUE(window.Initialize("Lighting Test", 800, 600));

    std::vector<const char*> instanceExtensions = window.GetRequiredInstanceExtensions();
    std::vector<const char*> deviceExtensions   = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

    VulkanContext::CreateInfo ci;
    ci.instanceExtensions = instanceExtensions;
    ci.deviceExtensions   = deviceExtensions;
    ci.enableValidation = false;

    VulkanContext ctx;
    DT_EXPECT_TRUE(ctx.InitializeInstance(ci));
    
    VkSurfaceKHR surface = window.CreateSurface(ctx.Instance());
    DT_EXPECT_TRUE(surface != VK_NULL_HANDLE);
    
    DT_EXPECT_TRUE(ctx.InitializeDevice(surface, deviceExtensions));

    LightingSystem lighting;
    DT_EXPECT_TRUE(lighting.Initialize(ctx));

    // Verify initial state
    const LightDataUBO& initialData = lighting.GetLightData();
    DT_EXPECT_EQ(initialData.pointLightCount, 0);
    DT_EXPECT_EQ(initialData.spotLightCount, 0);

    // Add lights
    DirectionalLight dirLight{};
    dirLight.direction = glm::vec4(1.0f, -1.0f, 1.0f, 0.0f);
    dirLight.color = glm::vec4(1.0f, 1.0f, 1.0f, 2.0f);
    lighting.SetDirectionalLight(dirLight);

    PointLight pointLight{};
    pointLight.position = glm::vec4(10.0f, 5.0f, 0.0f, 20.0f); // radius 20
    lighting.AddPointLight(pointLight);

    SpotLight spotLight{};
    spotLight.position = glm::vec4(0.0f, 10.0f, 0.0f, 15.0f); // radius 15
    lighting.AddSpotLight(spotLight);

    // Verify added lights
    const LightDataUBO& updatedData = lighting.GetLightData();
    DT_EXPECT_EQ(updatedData.pointLightCount, 1);
    DT_EXPECT_EQ(updatedData.spotLightCount, 1);
    DT_EXPECT_EQ(updatedData.dirLight.direction.x, 1.0f);

    // Test GPU update (should memcpy without crashing and clear dirty flag)
    lighting.UpdateGPUData(ctx);

    // Add another point light over limit if we set limit to 16, just test multiple
    for (int i = 0; i < 20; ++i) {
        lighting.AddPointLight(pointLight);
    }
    // Should clamp to 16
    DT_EXPECT_EQ(lighting.GetLightData().pointLightCount, 16);

    lighting.ClearLights();
    DT_EXPECT_EQ(lighting.GetLightData().pointLightCount, 0);

    lighting.Shutdown(ctx);

    // Cleanup
    vkDestroySurfaceKHR(ctx.Instance(), surface, nullptr);
    ctx.Shutdown();
    window.Shutdown();
}

