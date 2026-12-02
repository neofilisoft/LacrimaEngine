#include "TestFramework.h"

#include "core/filesystem/FileSystem.h"
#include "core/settings/EngineSettings.h"

#include <filesystem>

using namespace lacrima;

DT_TEST(EngineSettings_InitializeApplyAndReload)
{
    const std::string tempPath = FileSystem::NormalizeSeparators(
        (std::filesystem::temp_directory_path() / "lacrima_test_settings.cfg").string());

    FileSystem::Get().RemoveFile(tempPath);

    auto& settings = EngineSettings::Get();
    settings.Initialize(tempPath);

    settings.SetResolution(1920, 1080);
    settings.SetFullscreen(true);
    settings.SetMasterVolume(0.45f);
    settings.SetLanguage("th");
    settings.SetAntiAliasingMode(AntiAliasingMode::FSR);
    DT_EXPECT_TRUE(settings.IsDirty());

    bool callbackFired = false;
    const u32 listenerId = settings.AddChangeListener([&](const std::string& cat, const std::string& key) {
        if (cat == "Graphics" && key == "resolution")
        {
            callbackFired = true;
        }
    });

    DT_EXPECT_TRUE(settings.Apply());
    DT_EXPECT_TRUE(!settings.IsDirty());
    DT_EXPECT_TRUE(callbackFired);
    settings.RemoveChangeListener(listenerId);

    // Mutate in-memory then reload from disk to verify persistence.
    settings.SetResolution(800, 600);
    settings.Initialize(tempPath);
    DT_EXPECT_EQ(settings.GetResolutionWidth(), static_cast<u32>(1920));
    DT_EXPECT_EQ(settings.GetResolutionHeight(), static_cast<u32>(1080));
    DT_EXPECT_TRUE(settings.IsFullscreen());
    DT_EXPECT_NEAR(settings.GetMasterVolume(), 0.45f, 0.001f);
    DT_EXPECT_EQ(settings.GetLanguage(), std::string("th"));
    DT_EXPECT_EQ(static_cast<u32>(settings.GetAntiAliasingMode()), static_cast<u32>(AntiAliasingMode::FSR));

    FileSystem::Get().RemoveFile(tempPath);
}
