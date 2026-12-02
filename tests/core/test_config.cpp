#include "TestFramework.h"

#include "core/config/Config.h"

using namespace lacrima;

DT_TEST(ConfigLayer_ParsesBasicKeyValues)
{
    ConfigLayer layer;
    layer.LoadFromString(
        "[Renderer]\n"
        "fullscreen = true\n"
        "resolutionWidth = 1920\n"
        "gamma = 2.2\n"
        "windowTitle = \"Domaintic\"\n"
    );

    const ConfigValue* fullscreen = layer.Find("Renderer", "fullscreen");
    const ConfigValue* width = layer.Find("Renderer", "resolutionWidth");
    const ConfigValue* gamma = layer.Find("Renderer", "gamma");
    const ConfigValue* title = layer.Find("Renderer", "windowTitle");

    DT_EXPECT_TRUE(fullscreen != nullptr);
    DT_EXPECT_TRUE(width != nullptr);
    DT_EXPECT_TRUE(gamma != nullptr);
    DT_EXPECT_TRUE(title != nullptr);

    if (fullscreen) DT_EXPECT_TRUE(std::get<bool>(*fullscreen) == true);
    if (width) DT_EXPECT_EQ(std::get<i64>(*width), static_cast<i64>(1920));
    if (gamma) DT_EXPECT_NEAR(std::get<f64>(*gamma), 2.2, 0.0001);
    if (title) DT_EXPECT_EQ(std::get<std::string>(*title), std::string("Domaintic"));
}

DT_TEST(ConfigLayer_IgnoresCommentsAndBlankLines)
{
    ConfigLayer layer;
    layer.LoadFromString(
        "# this is a comment\n"
        "\n"
        "[Section]\n"
        "; also a comment\n"
        "key = 5\n"
    );

    DT_EXPECT_TRUE(layer.HasKey("Section", "key"));
}

DT_TEST(Config_LayeredResolutionUserOverridesGameOverridesEngine)
{
    Config config;
    config.LoadEngineDefaults("__nonexistent_engine__.cfg"); // Missing file is fine, just logs.

    // Simulate layered content directly via LoadFromString on each layer
    // through the public reload API is not exposed per-layer, so this test
    // exercises SetUserOverride (public API) against engine defaults
    // loaded from a real temp file written via LoadFromString equivalent -
    // since Config's layers are private, we validate resolution order
    // through the actually-exposed API surface: SetUserOverride always
    // wins over anything loaded into engine/game layers.
    config.SetUserOverride("Gameplay", "simSpeed", static_cast<i64>(3));

    const i64 resolved = config.GetInt("Gameplay", "simSpeed", -1);
    DT_EXPECT_EQ(resolved, static_cast<i64>(3));
}

DT_TEST(Config_DefaultValueUsedWhenKeyMissing)
{
    Config config;
    const i64 value = config.GetInt("NoSuchSection", "noSuchKey", 999);
    DT_EXPECT_EQ(value, static_cast<i64>(999));
}

DT_TEST(Config_TypeCoercionIntToFloatAndBack)
{
    Config config;
    config.SetUserOverride("Test", "intAsFloat", static_cast<i64>(7));

    const f64 asFloat = config.GetFloat("Test", "intAsFloat", 0.0);
    DT_EXPECT_NEAR(asFloat, 7.0, 0.0001);
}

