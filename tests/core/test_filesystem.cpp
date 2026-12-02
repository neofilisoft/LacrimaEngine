#include "TestFramework.h"

#include "core/filesystem/FileSystem.h"

using namespace lacrima;

DT_TEST(FileSystem_WriteAndReadEntireFileRoundTrip)
{
    FileSystem& fs = FileSystem::Get();
    fs.SetContentRoot("/tmp/dtengine_test_content");

    const std::string testData = "DTEngine filesystem round-trip test payload";
    const bool wrote = fs.WriteEntireFile("test_roundtrip.bin", testData.data(), testData.size());
    DT_EXPECT_TRUE(wrote);

    auto readBack = fs.ReadEntireFile("test_roundtrip.bin");
    DT_EXPECT_TRUE(readBack.has_value());

    if (readBack.has_value())
    {
        std::string readStr(reinterpret_cast<const char*>(readBack->data()), readBack->size());
        DT_EXPECT_EQ(readStr, testData);
    }
}

DT_TEST(FileSystem_ExistsReflectsActualState)
{
    FileSystem& fs = FileSystem::Get();
    fs.SetContentRoot("/tmp/dtengine_test_content");

    DT_EXPECT_TRUE(!fs.Exists("definitely_does_not_exist_xyz.bin"));

    const std::string data = "x";
    fs.WriteEntireFile("exists_test.bin", data.data(), data.size());
    DT_EXPECT_TRUE(fs.Exists("exists_test.bin"));
}

DT_TEST(FileSystem_PathUtilities)
{
    DT_EXPECT_EQ(FileSystem::GetExtension("objects/fridge/fridge_open.asset"), std::string(".asset"));
    DT_EXPECT_EQ(FileSystem::GetFileNameWithoutExtension("objects/fridge/fridge_open.asset"), std::string("fridge_open"));
    DT_EXPECT_EQ(FileSystem::NormalizeSeparators("a\\b\\c"), std::string("a/b/c"));
}

DT_TEST(FileSystem_CreateDirectoryRecursiveAndList)
{
    FileSystem& fs = FileSystem::Get();
    fs.SetContentRoot("/tmp/dtengine_test_content");

    const bool created = fs.CreateDirectoryRecursive("nested/dir/structure");
    DT_EXPECT_TRUE(created);
    DT_EXPECT_TRUE(fs.Exists("nested/dir/structure"));
}

