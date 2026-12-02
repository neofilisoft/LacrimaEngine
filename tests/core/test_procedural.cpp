// Copyright Neofilisoft. All Rights Reserved.
#include "TestFramework.h"
#include "core/math/Procedural.h"
#include "core/serialization/Serialization.h"
#include "core/reflection/Reflection.h"

namespace
{
    using namespace lacrima;
}

DT_TEST(Procedural_NoiseConfigSerialization)
{
    NoiseConfig originalConfig;
    originalConfig.seed = 42;
    originalConfig.frequency = 0.05f;
    originalConfig.amplitude = 2.5f;
    originalConfig.octaves = 4;
    originalConfig.persistence = 0.6f;
    originalConfig.lacunarity = 1.5f;

    std::vector<u8> buffer;
    
    // Write
    {
        BinaryWriter writer;
        const TypeInfo* info = TypeRegistry::Get().Find("NoiseConfig");
        LACRIMA_ASSERT(info != nullptr, "NoiseConfig not registered!");
        writer.WriteObject(&originalConfig, *info);
        buffer = writer.Data();
    }
    
    // Read
    NoiseConfig loadedConfig;
    // Set to some junk defaults to ensure they are overwritten
    loadedConfig.seed = 0;
    loadedConfig.frequency = 0.0f;
    loadedConfig.amplitude = 0.0f;
    loadedConfig.octaves = 0;
    loadedConfig.persistence = 0.0f;
    loadedConfig.lacunarity = 0.0f;
    
    {
        BinaryReader reader(buffer);
        const TypeInfo* info = TypeRegistry::Get().Find("NoiseConfig");
        bool ok = reader.ReadObject(&loadedConfig, *info);
        DT_EXPECT_TRUE(ok);
    }
    
    DT_EXPECT_EQ(loadedConfig.seed, originalConfig.seed);
    DT_EXPECT_NEAR(loadedConfig.frequency, originalConfig.frequency, 0.0001f);
    DT_EXPECT_NEAR(loadedConfig.amplitude, originalConfig.amplitude, 0.0001f);
    DT_EXPECT_EQ(loadedConfig.octaves, originalConfig.octaves);
    DT_EXPECT_NEAR(loadedConfig.persistence, originalConfig.persistence, 0.0001f);
    DT_EXPECT_NEAR(loadedConfig.lacunarity, originalConfig.lacunarity, 0.0001f);
}

DT_TEST(Procedural_PerlinNoiseReturnsValidRange)
{
    NoiseConfig config;
    config.seed = 12345;
    config.frequency = 0.1f;
    config.amplitude = 1.0f;
    config.octaves = 1;

    for (f32 x = 0.0f; x < 10.0f; x += 1.0f)
    {
        for (f32 y = 0.0f; y < 10.0f; y += 1.0f)
        {
            f32 noise = Procedural::PerlinNoise2D(Vec2(x, y), config);
            DT_EXPECT_TRUE(noise >= -1.0f && noise <= 1.0f);
        }
    }
}


