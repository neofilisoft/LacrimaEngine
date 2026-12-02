#include "TestFramework.h"
#include "core/logging/Logger.h"
#include "renderer/VulkanRenderer.h"
#include "renderer/vulkan/VulkanMemoryAllocator.h"
#include "renderer/resource/GPUTexture.h"
#include "runtime/SimulationSnapshot.h"

namespace lacrima::test
{
    DT_TEST(VulkanRenderer_SmokeTest)
    {
        // Suppress console output for validation warning checks during test run
        Logger::Get().SetMinLevel(LogCategory::Renderer, LogLevel::Info);

        VulkanRenderer renderer;
        
        // Initialize renderer: boots window and compiles embedded shaders
        const bool initSuccess = renderer.Initialize();
        DT_EXPECT_TRUE(initSuccess);
        
        if (initSuccess)
        {
            // Build a test snapshot containing one simulated agent quad
            SimSnapshot testSnapshot;
            testSnapshot.tickIndex = 100;
            testSnapshot.simTimeSeconds = 4.0;
            testSnapshot.timeScale = 1.0f;
            
            RenderProxy agent{};
            agent.entityId = 12345;
            agent.positionX = 1.5f;
            agent.positionZ = -2.0f;
            agent.visualId = lacrima::StringID("1");
            testSnapshot.proxies.push_back(agent);
            
            // Render should record commands, update projection UBO and push constants,
            // submit to queue, and present without issues.
            renderer.Render(testSnapshot);
            
            // Test loading cooked texture
            renderer::VulkanMemoryAllocator allocator;
            allocator.Initialize(&renderer.GetContext());

            // Initialize texture and mesh
            renderer::GPUTexture texture;
            bool loadTexSuccess = texture.LoadFromCookedFile(renderer.GetContext(), allocator, "source/engine/asset/PixelSpaces_Free_Pack.asset");
            DT_EXPECT_TRUE(loadTexSuccess);
            texture.Shutdown(renderer.GetContext(), allocator);

            // Teardown everything cleanly
            renderer.Shutdown();
        }
    }
}


