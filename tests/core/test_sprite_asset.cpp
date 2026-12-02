#include "TestFramework.h"
#include "core/asset/SpriteAnimationAsset.h"

#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <zlib.h>

namespace
{
#pragma pack(push, 1)
    struct AssetHeader
    {
        char magic[4];
        lacrima::u32 version;
        lacrima::u32 type;
        lacrima::u32 isCompressed;
        lacrima::u32 uncompressedSize;
    };

    struct SpritePayloadHeader
    {
        lacrima::u32 width;
        lacrima::u32 height;
        lacrima::f32 framesPerSecond;
        lacrima::u32 looping;
        lacrima::u32 pixelPerfect;
        lacrima::u32 frameCount;
        lacrima::u32 frameNameBytes;
    };
#pragma pack(pop)

    struct SpriteAtlasMetadata
    {
        lacrima::u32 atlasColumns;
        lacrima::u32 atlasRows;
    };
}

namespace lacrima::test
{
    DT_TEST(SpriteAnimationAsset_LoadsUncompressedManifest)
    {
        const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "dt_sprite_animation_test.asset";
        const std::string names = "0.png\n1.png\n10.png\n";

        AssetHeader header{{'D', 'T', 'A', 'S'}, 2, 4, 0,
                           static_cast<u32>(names.size())};
        SpritePayloadHeader payload{64, 96, 8.0f, 1, 1, 3,
                                    static_cast<u32>(names.size())};

        {
            std::ofstream output(path, std::ios::binary);
            output.write(reinterpret_cast<const char*>(&header), sizeof(header));
            output.write(reinterpret_cast<const char*>(&payload), sizeof(payload));
            output.write(names.data(), static_cast<std::streamsize>(names.size()));
        }

        asset::SpriteAnimationAsset asset;
        DT_EXPECT_TRUE(asset.LoadFromFile(path.string()));
        DT_EXPECT_EQ(asset.Width(), 64u);
        DT_EXPECT_EQ(asset.Height(), 96u);
        DT_EXPECT_NEAR(asset.FramesPerSecond(), 8.0f, 0.001f);
        DT_EXPECT_TRUE(asset.IsLooping());
        DT_EXPECT_TRUE(asset.IsPixelPerfect());
        DT_EXPECT_EQ(asset.FrameCount(), 3u);
        DT_EXPECT_TRUE(asset.FramePath(0) == "0.png");
        DT_EXPECT_TRUE(asset.FramePath(2) == "10.png");

        std::filesystem::remove(path);
    }
}
namespace lacrima::test
{
    DT_TEST(SpriteAnimationAsset_LoadsCompressedManifest)
    {
        const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "dt_sprite_animation_compressed_test.asset";
        const std::string names = "idle_0.png\nidle_1.png\nidle_2.png\n";

        std::vector<unsigned char> compressed(compressBound(static_cast<uLong>(names.size())));
        uLongf compressedSize = static_cast<uLongf>(compressed.size());
        const int compressResult = compress(compressed.data(), &compressedSize,
                                            reinterpret_cast<const unsigned char*>(names.data()),
                                            static_cast<uLong>(names.size()));
        DT_EXPECT_EQ(compressResult, Z_OK);
        compressed.resize(static_cast<size_t>(compressedSize));

        AssetHeader header{{'D', 'T', 'A', 'S'}, 2, 4, 1,
                           static_cast<u32>(names.size())};
        SpritePayloadHeader payload{32, 32, 12.0f, 0, 1, 3,
                                    static_cast<u32>(names.size())};

        {
            std::ofstream output(path, std::ios::binary);
            output.write(reinterpret_cast<const char*>(&header), sizeof(header));
            output.write(reinterpret_cast<const char*>(&payload), sizeof(payload));
            output.write(reinterpret_cast<const char*>(compressed.data()),
                         static_cast<std::streamsize>(compressed.size()));
        }

        asset::SpriteAnimationAsset asset;
        DT_EXPECT_TRUE(asset.LoadFromFile(path.string()));
        DT_EXPECT_EQ(asset.FrameCount(), 3u);
        DT_EXPECT_NEAR(asset.FramesPerSecond(), 12.0f, 0.001f);
        DT_EXPECT_TRUE(!asset.IsLooping());
        DT_EXPECT_TRUE(asset.FramePath(1) == "idle_1.png");

        std::filesystem::remove(path);
    }
}
namespace lacrima::test
{
    DT_TEST(SpriteAnimationAsset_LoadsAtlasMetadata)
    {
        const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "dt_sprite_animation_atlas_test.asset";
        const std::string names = "idle_0.png\nidle_1.png\n";
        SpriteAtlasMetadata metadata{4, 2};
        std::vector<unsigned char> payload(names.begin(), names.end());
        const auto* metadataBytes = reinterpret_cast<const unsigned char*>(&metadata);
        payload.insert(payload.end(), metadataBytes, metadataBytes + sizeof(metadata));

        AssetHeader header{{'D', 'T', 'A', 'S'}, 2, 4, 0,
                           static_cast<u32>(payload.size())};
        SpritePayloadHeader sprite{32, 32, 10.0f, 1, 1, 2,
                                   static_cast<u32>(names.size())};
        {
            std::ofstream output(path, std::ios::binary);
            output.write(reinterpret_cast<const char*>(&header), sizeof(header));
            output.write(reinterpret_cast<const char*>(&sprite), sizeof(sprite));
            output.write(reinterpret_cast<const char*>(payload.data()),
                         static_cast<std::streamsize>(payload.size()));
        }

        asset::SpriteAnimationAsset asset;
        DT_EXPECT_TRUE(asset.LoadFromFile(path.string()));
        DT_EXPECT_EQ(asset.AtlasColumns(), 4u);
        DT_EXPECT_EQ(asset.AtlasRows(), 2u);
        DT_EXPECT_EQ(asset.FrameCount(), 2u);
        std::filesystem::remove(path);
    }
}
