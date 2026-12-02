#include "TestFramework.h"

#include "core/math/Math.h"
#include "core/reflection/Reflection.h"
#include "core/serialization/Serialization.h"
#include "core/uuid/UUID.h"

#include <vector>

using namespace lacrima;

namespace
{
    struct InnerStruct
    {
        f32 weight = 0.0f;
        std::string label;

        REFLECT_BEGIN(InnerStruct)
            REFLECT_FIELD(weight)
            REFLECT_FIELD(label)
        REFLECT_END()
    };

    struct TestComponent
    {
        f32 hunger = 100.0f;
        i32 age = 0;
        bool isAlive = true;
        std::string name;
        Vec3 position;
        UUID id;
        InnerStruct inner;
        std::vector<f32> scoreHistory;
        std::vector<InnerStruct> traits;

        REFLECT_BEGIN(TestComponent)
            REFLECT_FIELD(hunger)
            REFLECT_FIELD(age)
            REFLECT_FIELD(isAlive)
            REFLECT_FIELD(name)
            REFLECT_FIELD(position)
            REFLECT_FIELD(id)
            REFLECT_FIELD(inner)
            REFLECT_FIELD_ARRAY(scoreHistory)
            REFLECT_FIELD_ARRAY(traits)
        REFLECT_END()
    };

    struct TestMigrationComponent
    {
        i32 oldField = 0;
        i32 newField = 0;

        REFLECT_BEGIN(TestMigrationComponent)
            REFLECT_FIELD(oldField)
            REFLECT_FIELD(newField)
        REFLECT_END()
    };
}

static bool g_migrationCalled = false;

DT_TEST(Reflection_TypeInfoHasExpectedFields)
{
    const TypeInfo& info = TestComponent::StaticTypeInfo();

    DT_EXPECT_EQ(info.fields.size(), static_cast<usize>(9));
    DT_EXPECT_TRUE(info.name == std::string_view("TestComponent"));
}

DT_TEST(Reflection_TypeRegistryLookup)
{
    // Force instantiation (the static registrar only runs once
    // StaticTypeInfo() has been referenced at least once by this TU).
    (void)TestComponent::StaticTypeInfo();

    const TypeInfo* found = TypeRegistry::Get().Find("TestComponent");
    DT_EXPECT_TRUE(found != nullptr);
    if (found != nullptr)
    {
        DT_EXPECT_EQ(found->nameHash, TestComponent::StaticTypeInfo().nameHash);
    }
}

DT_TEST(Serialization_BinaryRoundTripPrimitivesAndMath)
{
    TestComponent original;
    original.hunger = 42.5f;
    original.age = 27;
    original.isAlive = false;
    original.name = "TestSim";
    original.position = Vec3(1.0f, 2.0f, 3.0f);
    original.id = UUID::Generate();
    original.inner.weight = 9.5f;
    original.inner.label = "inner-label";

    BinaryWriter writer;
    writer.WriteObject(&original, TestComponent::StaticTypeInfo());

    BinaryReader reader(writer.Data());
    TestComponent restored;
    const bool ok = reader.ReadObject(&restored, TestComponent::StaticTypeInfo());

    DT_EXPECT_TRUE(ok);
    DT_EXPECT_NEAR(restored.hunger, original.hunger, 0.0001f);
    DT_EXPECT_EQ(restored.age, original.age);
    DT_EXPECT_EQ(restored.isAlive, original.isAlive);
    DT_EXPECT_EQ(restored.name, original.name);
    DT_EXPECT_NEAR(restored.position.x, original.position.x, 0.0001f);
    DT_EXPECT_NEAR(restored.position.y, original.position.y, 0.0001f);
    DT_EXPECT_NEAR(restored.position.z, original.position.z, 0.0001f);
    DT_EXPECT_EQ(restored.id.High(), original.id.High());
    DT_EXPECT_EQ(restored.id.Low(), original.id.Low());
    DT_EXPECT_NEAR(restored.inner.weight, original.inner.weight, 0.0001f);
    DT_EXPECT_EQ(restored.inner.label, original.inner.label);
}

DT_TEST(Serialization_BinaryRoundTripDynamicArrayOfPrimitives)
{
    TestComponent original;
    original.scoreHistory = { 1.0f, 2.5f, -3.75f, 100.0f };

    BinaryWriter writer;
    writer.WriteObject(&original, TestComponent::StaticTypeInfo());

    BinaryReader reader(writer.Data());
    TestComponent restored;
    reader.ReadObject(&restored, TestComponent::StaticTypeInfo());

    DT_EXPECT_EQ(restored.scoreHistory.size(), original.scoreHistory.size());
    if (restored.scoreHistory.size() == original.scoreHistory.size())
    {
        for (usize i = 0; i < original.scoreHistory.size(); ++i)
        {
            DT_EXPECT_NEAR(restored.scoreHistory[i], original.scoreHistory[i], 0.0001f);
        }
    }
}

DT_TEST(Serialization_BinaryRoundTripDynamicArrayOfStructs)
{
    TestComponent original;
    original.traits.push_back(InnerStruct{ 1.5f, "brave" });
    original.traits.push_back(InnerStruct{ 2.5f, "clumsy" });
    original.traits.push_back(InnerStruct{ 3.5f, "neat" });

    BinaryWriter writer;
    writer.WriteObject(&original, TestComponent::StaticTypeInfo());

    BinaryReader reader(writer.Data());
    TestComponent restored;
    reader.ReadObject(&restored, TestComponent::StaticTypeInfo());

    DT_EXPECT_EQ(restored.traits.size(), static_cast<usize>(3));
    if (restored.traits.size() == 3)
    {
        DT_EXPECT_NEAR(restored.traits[0].weight, 1.5f, 0.0001f);
        DT_EXPECT_EQ(restored.traits[0].label, std::string("brave"));
        DT_EXPECT_NEAR(restored.traits[2].weight, 3.5f, 0.0001f);
        DT_EXPECT_EQ(restored.traits[2].label, std::string("neat"));
    }
}

DT_TEST(Serialization_BinaryReaderRejectsTypeMismatch)
{
    InnerStruct inner;
    inner.weight = 1.0f;

    BinaryWriter writer;
    writer.WriteObject(&inner, InnerStruct::StaticTypeInfo());

    BinaryReader reader(writer.Data());
    TestComponent wrongType;
    const bool ok = reader.ReadObject(&wrongType, TestComponent::StaticTypeInfo());

    DT_EXPECT_TRUE(!ok); // Type hash mismatch should be detected, not silently misread.
}

DT_TEST(Serialization_JsonOutputContainsExpectedFields)
{
    TestComponent component;
    component.name = "JsonTestSim";
    component.hunger = 55.0f;
    component.traits.push_back(InnerStruct{ 1.0f, "tag" });

    JsonWriter jsonWriter;
    const std::string json = jsonWriter.WriteObject(&component, TestComponent::StaticTypeInfo());

    DT_EXPECT_TRUE(json.find("\"name\"") != std::string::npos);
    DT_EXPECT_TRUE(json.find("JsonTestSim") != std::string::npos);
    DT_EXPECT_TRUE(json.find("\"hunger\"") != std::string::npos);
    DT_EXPECT_TRUE(json.find("55") != std::string::npos);
    DT_EXPECT_TRUE(json.find("\"traits\"") != std::string::npos);
}

DT_TEST(UUID_GenerateProducesUniqueNonNullIds)
{
    UUID a = UUID::Generate();
    UUID b = UUID::Generate();

    DT_EXPECT_TRUE(!a.IsNull());
    DT_EXPECT_TRUE(!b.IsNull());
    DT_EXPECT_TRUE(a != b);
}

DT_TEST(UUID_StringRoundTrip)
{
    UUID original = UUID::Generate();
    std::string str = original.ToString();
    UUID restored = UUID::FromString(str);

    DT_EXPECT_EQ(original.High(), restored.High());
    DT_EXPECT_EQ(original.Low(), restored.Low());
}

DT_TEST(Serialization_MigrationIsCalledForOlderVersion)
{
    g_migrationCalled = false;

    // 1. Force version 1 for writing (simulating an old save format)
    RegisterSchemaVersion(TestMigrationComponent::StaticTypeInfo().nameHash, 1);
    
    TestMigrationComponent oldData;
    oldData.oldField = 42;
    oldData.newField = 0;
    
    BinaryWriter writer;
    writer.WriteObject(&oldData, TestMigrationComponent::StaticTypeInfo());
    
    // 2. Set current version to 2 (simulating engine update)
    RegisterSchemaVersion(TestMigrationComponent::StaticTypeInfo().nameHash, 2);
    
    RegisterMigration(TestMigrationComponent::StaticTypeInfo().nameHash,
        [](BinaryReader& reader, u32 storedVersion, void* object) -> bool
        {
            g_migrationCalled = true;
            DT_EXPECT_EQ(storedVersion, 1u);
            
            TestMigrationComponent* comp = static_cast<TestMigrationComponent*>(object);
            
            comp->oldField = reader.ReadPrimitive<i32>();
            reader.ReadPrimitive<i32>(); // discard the newField written by our dummy V1 writer
            
            comp->newField = 99;
            return true;
        });

    BinaryReader reader(writer.Data());
    TestMigrationComponent restored;
    restored.newField = 0;
    bool ok = reader.ReadObject(&restored, TestMigrationComponent::StaticTypeInfo());
    
    DT_EXPECT_TRUE(ok);
    DT_EXPECT_TRUE(g_migrationCalled);
    DT_EXPECT_EQ(restored.oldField, 42);
    DT_EXPECT_EQ(restored.newField, 99);
}

