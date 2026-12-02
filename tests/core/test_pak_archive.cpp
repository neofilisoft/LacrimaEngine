#include "TestFramework.h"

#include "core/filesystem/PakArchive.h"

#include <filesystem>
#include <string>
#include <vector>

using namespace lacrima;

DT_TEST(PakArchive_WriteCompressAndReadRoundTrip)
{
    const std::string pakPath = (std::filesystem::temp_directory_path() / "lacrima_test_game.pak").string();
    std::error_code ec;
    std::filesystem::remove(pakPath, ec);

    const std::string textPayload = "Lacrima Engine Pak Payload - Repeating data for ZSTD compression verification! "
                                    "Lacrima Engine Pak Payload - Repeating data for ZSTD compression verification!";
    const std::vector<u8> bytes(textPayload.begin(), textPayload.end());

    PakWriter writer;
    DT_EXPECT_TRUE(writer.AddMemory("assets/config/game.ini", bytes, true));
    DT_EXPECT_TRUE(writer.AddMemory("assets/raw/uncompressed.bin", { 1, 2, 3, 4 }, false));
    DT_EXPECT_EQ(writer.EntryCount(), static_cast<usize>(2));
    DT_EXPECT_TRUE(writer.WriteToFile(pakPath));

    PakArchive archive;
    DT_EXPECT_TRUE(archive.Open(pakPath));
    DT_EXPECT_EQ(archive.EntryCount(), static_cast<usize>(2));
    DT_EXPECT_TRUE(archive.Contains("assets/config/game.ini"));
    DT_EXPECT_TRUE(archive.Contains("/assets/raw/uncompressed.bin"));

    const auto readText = archive.ReadEntry("assets/config/game.ini");
    DT_EXPECT_TRUE(readText.has_value());
    DT_EXPECT_EQ(std::string(readText->begin(), readText->end()), textPayload);

    const auto readRaw = archive.ReadEntry("assets/raw/uncompressed.bin");
    DT_EXPECT_TRUE(readRaw.has_value());
    DT_EXPECT_EQ(readRaw->size(), static_cast<usize>(4));
    DT_EXPECT_EQ((*readRaw)[2], static_cast<u8>(3));

    archive.Close();
    std::filesystem::remove(pakPath, ec);
}
