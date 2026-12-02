#include "TestFramework.h"
#include "simulation/world/SimulationWorld.h"
#include "core/serialization/Serialization.h"
#include "core/asset/AssetManager.h"
#include "core/filesystem/FileSystem.h"
#include "scripting/ScriptHotReload.h"
#include <cmath>

using namespace lacrima;
using namespace lacrima::sim;

// Dummy asset for testing AssetManager
struct DummyAsset : public lacrima::IAsset
{
    std::string path;
    bool LoadFromFile(const std::string& p) override
    {
        path = p;
        return true;
    }
};

DT_TEST(AssetManagerCaching)
{
    lacrima::AssetManager& manager = lacrima::AssetManager::Get();

    // Load first time
    auto asset1 = manager.LoadAsset<DummyAsset>("test_path.txt");
    DT_EXPECT_TRUE(asset1 != nullptr);
    DT_EXPECT_EQ(asset1->path, std::string("test_path.txt"));

    // Load second time, should be same pointer
    auto asset2 = manager.LoadAsset<DummyAsset>("test_path.txt");
    DT_EXPECT_EQ(asset1.get(), asset2.get());

    // Drop all references, cache should hold it weakly
    asset1.reset();
    asset2.reset();

    // Garbage collect should remove it
    manager.GarbageCollect();

    // Load third time, should be a new pointer
    auto asset3 = manager.LoadAsset<DummyAsset>("test_path.txt");
    DT_EXPECT_TRUE(asset3 != nullptr);
}

DT_TEST(FileSystem_AtomicWriteForHotUpdate)
{
    const char payload[] = "return 42";
    const std::string path = "test_atomic_hot_update.lua";
    auto& fileSystem = lacrima::FileSystem::Get();
    DT_EXPECT_TRUE(fileSystem.WriteEntireFileAtomic(path, payload, sizeof(payload) - 1));
    auto loaded = fileSystem.ReadEntireFile(path);
    DT_EXPECT_TRUE(loaded.has_value());
    DT_EXPECT_EQ(loaded->size(), sizeof(payload) - 1);
    std::remove(path.c_str());
}
DT_TEST(ScriptHotReload_RequiresVerifierBeforeInstall)
{
    const char payload[] = "return 7";
    const std::string path = "test_verified_hot_update.lua";
    lacrima::script::ScriptHotReload reload;
    DT_EXPECT_TRUE(!reload.InstallFile(path, payload, sizeof(payload) - 1, {}));
    DT_EXPECT_TRUE(reload.InstallFile(path, payload, sizeof(payload) - 1,
        [](const std::string&, const void*, lacrima::usize) { return true; }));
    std::remove(path.c_str());
}
DT_TEST(ScriptHotReload_RejectsTraversalPaths)
{
    const char payload[] = "return 11";
    lacrima::script::ScriptHotReload reload;
    const auto verifier = [](const std::string&, const void*, lacrima::usize) { return true; };
    DT_EXPECT_TRUE(!reload.InstallFile("../escape.lua", payload, sizeof(payload) - 1, verifier));
    DT_EXPECT_TRUE(!reload.InstallFile("C:/escape.lua", payload, sizeof(payload) - 1, verifier));
    DT_EXPECT_TRUE(!reload.InstallFile("/absolute/escape.lua", payload, sizeof(payload) - 1, verifier));
}
DT_TEST(ScriptHotReload_ManifestRejectsMismatchedPayload)
{
    const char payload[] = "return 8";
    const std::string path = "test_manifest_hot_update.lua";
    lacrima::script::ScriptHotReload reload;
    lacrima::script::ScriptHotReload::ManifestEntry entry;
    entry.path = path;
    entry.sizeBytes = sizeof(payload) - 1;
    entry.contentHash = lacrima::script::ScriptHotReload::HashPayload(payload, sizeof(payload) - 1);
    DT_EXPECT_TRUE(reload.InstallFile(entry, payload, sizeof(payload) - 1,
        [](const std::string&, const void*, lacrima::usize) { return true; }));
    const char tampered[] = "return 9";
    DT_EXPECT_TRUE(!reload.InstallFile(entry, tampered, sizeof(tampered) - 1,
        [](const std::string&, const void*, lacrima::usize) { return true; }));
    std::remove(path.c_str());
}

DT_TEST(ScriptHotReload_BundleRollsBackOnInstallFailure)
{
    const std::string firstPath = "test_bundle_first.lua";
    const std::string secondPath = "test_bundle_second.lua";
    const char oldFirst[] = "old";
    const char newFirst[] = "new";
    const char newSecond[] = "second";
    auto& fs = lacrima::FileSystem::Get();
    DT_EXPECT_TRUE(fs.WriteEntireFileAtomic(firstPath, oldFirst, sizeof(oldFirst) - 1));

    lacrima::script::ScriptHotReload::BundlePayload first;
    first.manifest.path = firstPath;
    first.data = newFirst;
    first.sizeBytes = sizeof(newFirst) - 1;
    first.manifest.sizeBytes = first.sizeBytes;
    first.manifest.contentHash = lacrima::script::ScriptHotReload::HashPayload(first.data, first.sizeBytes);

    lacrima::script::ScriptHotReload::BundlePayload second;
    second.manifest.path = secondPath;
    second.data = newSecond;
    second.sizeBytes = sizeof(newSecond) - 1;
    second.manifest.sizeBytes = second.sizeBytes;
    second.manifest.contentHash = lacrima::script::ScriptHotReload::HashPayload(second.data, second.sizeBytes);

    int verifierCalls = 0;
    lacrima::script::ScriptHotReload reload;
    DT_EXPECT_TRUE(!reload.InstallBundle({first, second},
        [&verifierCalls](const std::string&, const void*, lacrima::usize)
        {
            ++verifierCalls;
            return verifierCalls != 4;
        }));
    auto restored = fs.ReadEntireFile(firstPath);
    DT_EXPECT_TRUE(restored.has_value());
    DT_EXPECT_EQ(std::string(reinterpret_cast<const char*>(restored->data()), restored->size()), std::string(oldFirst));
    DT_EXPECT_TRUE(!fs.Exists(secondPath));
    fs.RemoveFile(firstPath);
    fs.RemoveFile(secondPath);
}

DT_TEST(ScriptHotReload_SignedBundlePolicy)
{
    const char payload[] = "return 12";
    const std::string path = "test_signed_bundle.lua";
    lacrima::script::ScriptHotReload::BundlePayload item;
    item.manifest.path = path;
    item.data = payload;
    item.sizeBytes = sizeof(payload) - 1;
    item.manifest.sizeBytes = item.sizeBytes;
    item.manifest.contentHash = lacrima::script::ScriptHotReload::HashPayload(item.data, item.sizeBytes);

    const unsigned char signature[] = {0x01, 0x02, 0x03};
    lacrima::script::ScriptHotReload::BundleMetadata metadata;
    metadata.bundleId = "hellverdict-content";
    metadata.channel = "stable";
    metadata.version = 2;
    metadata.minRuntimeVersion = 3;

    lacrima::script::ScriptHotReload::BundlePolicy policy;
    policy.acceptedChannel = "stable";
    policy.installedVersion = 1;
    policy.runtimeVersion = 3;

    bool verifierCalled = false;
    lacrima::script::ScriptHotReload reload;
    DT_EXPECT_TRUE(reload.InstallSignedBundle(metadata, {item}, signature, sizeof(signature),
        [&verifierCalled](const auto& signedMetadata, const auto&, const void*, lacrima::usize)
        {
            verifierCalled = signedMetadata.bundleId == "hellverdict-content";
            return verifierCalled;
        }, policy));
    DT_EXPECT_TRUE(verifierCalled);
    DT_EXPECT_TRUE(lacrima::FileSystem::Get().Exists(path));
    lacrima::FileSystem::Get().RemoveFile(path);

    policy.acceptedChannel = "beta";
    DT_EXPECT_TRUE(!reload.InstallSignedBundle(metadata, {item}, signature, sizeof(signature),
        [](const auto&, const auto&, const void*, lacrima::usize) { return true; }, policy));
}
DT_TEST(SimulationWorldSaveLoadState)
{
    lacrima::sim::SimulationWorld world(0);

    // Setup some state
    lacrima::Entity e1 = world.CreateEntity();
    lacrima::Entity e2 = world.CreateEntity();

    auto& tc1 = world.Transforms().Add(e1);
    tc1.x = 10.0f;
    tc1.y = 20.0f;

    

    auto& sprite = world.Sprites().Add(e1);
    sprite.animationEnabled = true;
    sprite.animationClip.atlasTexture = lacrima::StringID("textures/player_atlas");
    sprite.animationClip.firstFrame = 4;
    sprite.animationClip.frameCount = 6;
    sprite.animationClip.atlasColumns = 4;
    sprite.animationClip.atlasRows = 2;
    sprite.animationClip.framesPerSecond = 8.0f;
    sprite.animationPlayer.timeSeconds = 0.375f;
    sprite.animationPlayer.frame = 7;

    // Save
    std::printf("Saving state...\n");
    std::fflush(stdout);
    lacrima::BinaryWriter writer;
    world.SaveState(writer);
    const std::vector<lacrima::u8>& data = writer.Data();
    DT_EXPECT_TRUE(!data.empty());

    // Create a new world to load into
    std::printf("Creating loadedWorld...\n");
    std::fflush(stdout);
    lacrima::sim::SimulationWorld loadedWorld(0);
    lacrima::BinaryReader reader(data);
    
    std::printf("Loading state...\n");
    std::fflush(stdout);
    bool loaded = loadedWorld.LoadState(reader);
    std::printf("LoadState done.\n");
    std::fflush(stdout);
    DT_EXPECT_TRUE(loaded == true);
    DT_EXPECT_EQ(loadedWorld.LiveEntityCount(), (usize)2);

    auto* loadedSprite = loadedWorld.Sprites().Get(e1);
    DT_EXPECT_TRUE(loadedSprite != nullptr);
    DT_EXPECT_TRUE(loadedSprite->animationEnabled);
    DT_EXPECT_EQ(loadedSprite->animationClip.firstFrame, (u32)4);
    DT_EXPECT_EQ(loadedSprite->animationClip.atlasColumns, (u32)4);
    DT_EXPECT_NEAR(loadedSprite->animationPlayer.timeSeconds, 0.375f, 0.0001f);
    DT_EXPECT_EQ(loadedSprite->animationPlayer.frame, (u32)7);

    // Test ZSTD compressed file I/O
    std::string testFile = "test_compressed_save.dtsave";
    bool savedToFile = world.SaveToFile(testFile);
    DT_EXPECT_TRUE(savedToFile);
    
    lacrima::sim::SimulationWorld world3(0);
    bool loadedFromFile = world3.LoadFromFile(testFile);
    DT_EXPECT_TRUE(loadedFromFile);
    DT_EXPECT_EQ(world3.LiveEntityCount(), (usize)2);
    
    // Clean up
    std::remove(testFile.c_str());

    // Verify e1
    // The indices should match because they were created in the same order
    auto* loadedTc1 = loadedWorld.GetTransform(e1);
    DT_EXPECT_TRUE(loadedTc1 != nullptr);
    DT_EXPECT_NEAR(loadedTc1->x, 10.0f, 0.001f);
    DT_EXPECT_NEAR(loadedTc1->y, 20.0f, 0.001f);

    // Verify e2
    
    
    std::printf("Test finished. Destructors next.\n");
    std::fflush(stdout);
}


