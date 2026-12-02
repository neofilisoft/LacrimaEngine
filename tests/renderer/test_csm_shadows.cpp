// Copyright Neofilisoft. All Rights Reserved.
#include "../core/TestFramework.h"
#include "renderer/pass/CSMShadowPass.h"
#include "renderer/vulkan/VulkanContext.h"
#include "renderer/sdl/SDLWindow.h"
#include "core/math/Math.h"
#include <cmath>

using namespace lacrima;
using namespace lacrima::renderer;

DT_TEST(CSM_FrustumSplitter_ComputeSplits)
{
    const float nearZ = 0.1f;
    const float farZ  = 500.0f;
    const float lambda = 0.75f;

    CSMFrustumSplitter::Splits splits = CSMFrustumSplitter::ComputeSplits(nearZ, farZ, lambda);

    // Verify all 4 cascades are strictly increasing
    DT_EXPECT_TRUE(splits.cascadeNear[0] >= nearZ);
    DT_EXPECT_TRUE(splits.cascadeFar[0] > splits.cascadeNear[0]);

    for (u32 i = 1; i < kCSMCascadeCount; ++i)
    {
        DT_EXPECT_NEAR(splits.cascadeNear[i], splits.cascadeFar[i - 1], 1e-4f);
        DT_EXPECT_TRUE(splits.cascadeFar[i] > splits.cascadeNear[i]);
    }

    // Farthest split should reach approximately farZ
    DT_EXPECT_TRUE(std::abs(splits.cascadeFar[kCSMCascadeCount - 1] - farZ) < 1.0f);
}

DT_TEST(CSM_FrustumSplitter_ExtractCornersAndBuildMatrix)
{
    const Mat4 view = Mat4::LookAt(Vec3(0.0f, 10.0f, 20.0f), Vec3(0.0f, 0.0f, 0.0f), Vec3(0.0f, 1.0f, 0.0f));
    const Mat4 proj = Mat4::Perspective(45.0f * (3.14159265f / 180.0f), 16.0f / 9.0f, 0.1f, 100.0f);
    const Mat4 invViewProj = (proj * view).Inverted();

    Vec3 corners[8];
    CSMFrustumSplitter::ExtractFrustumCorners(invViewProj, 0.1f, 25.0f, 0.1f, 100.0f, corners);

    // Check all 8 corners are finite
    for (u32 i = 0; i < 8; ++i)
    {
        DT_EXPECT_TRUE(!std::isnan(corners[i].x) && !std::isinf(corners[i].x));
        DT_EXPECT_TRUE(!std::isnan(corners[i].y) && !std::isinf(corners[i].y));
        DT_EXPECT_TRUE(!std::isnan(corners[i].z) && !std::isinf(corners[i].z));
    }

    // Direction TO sun
    Vec3 sunDir = Vec3(0.5f, 1.0f, 0.3f).Normalized();
    Mat4 lightMatrix = CSMFrustumSplitter::BuildLightSpaceMatrix(sunDir, corners, static_cast<float>(kCSMResolution));

    // Verify matrix is non-zero
    float sumAbs = 0.0f;
    for (u32 i = 0; i < 16; ++i)
    {
        sumAbs += std::abs(lightMatrix.m[i]);
    }
    DT_EXPECT_TRUE(sumAbs > 0.1f);

    Vec3 distantCorners[8];
    CSMFrustumSplitter::ExtractFrustumCorners(invViewProj, 50.0f, 75.0f, 0.1f, 100.0f, distantCorners);
    DT_EXPECT_TRUE((corners[0] - distantCorners[0]).Length() > 1.0f);
}

DT_TEST(CSM_ShadowPass_Lifecycle)
{
    SDLWindow window;
    DT_EXPECT_TRUE(window.Initialize("CSM Test", 800, 600));

    std::vector<const char*> instanceExtensions = window.GetRequiredInstanceExtensions();
    std::vector<const char*> deviceExtensions   = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

    VulkanContext::CreateInfo ci;
    ci.instanceExtensions = instanceExtensions;
    ci.deviceExtensions   = deviceExtensions;
    ci.enableValidation   = false;

    VulkanContext ctx;
    DT_EXPECT_TRUE(ctx.InitializeInstance(ci));

    VkSurfaceKHR surface = window.CreateSurface(ctx.Instance());
    DT_EXPECT_TRUE(surface != VK_NULL_HANDLE);

    DT_EXPECT_TRUE(ctx.InitializeDevice(surface, deviceExtensions));

    CSMShadowPass csm;
    DT_EXPECT_TRUE(csm.Initialize(ctx));
    DT_EXPECT_TRUE(csm.IsInitialized());
    DT_EXPECT_TRUE(csm.GetShadowMapArrayView() != VK_NULL_HANDLE);
    DT_EXPECT_TRUE(csm.GetShadowSampler() != VK_NULL_HANDLE);

    // Test uploading light-space matrices
    Mat4 testMatrices[kCSMCascadeCount];
    for (u32 i = 0; i < kCSMCascadeCount; ++i)
    {
        testMatrices[i] = Mat4::Identity();
    }
    csm.UploadLightSpaceMatrices(ctx, testMatrices);

    // Shutdown and verify clean release
    csm.Shutdown(ctx);
    DT_EXPECT_TRUE(!csm.IsInitialized());

    vkDestroySurfaceKHR(ctx.Instance(), surface, nullptr);
    ctx.Shutdown();
    window.Shutdown();
}
