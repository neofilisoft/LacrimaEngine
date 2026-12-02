#include "core/TestFramework.h"
#include <physics/PhysicsEngine.h>
#include <physics/IPhysicsSystem.h>
#include <physics/IPhysicsBody.h>

using namespace lacrima::physics;

DT_TEST(PhysicsEngine_Initialize)
{
    auto system = PhysicsEngine::CreatePhysicsSystem(PhysicsBackend::Jolt3D);
    DT_EXPECT_TRUE(system != nullptr);

    bool initResult = system->Initialize();
    DT_EXPECT_TRUE(initResult);

    // Create a simple box body
    PhysicsBodyDesc desc;
    desc.bodyType = PhysicsBodyType::Dynamic;
    desc.shapeType = PhysicsShapeType::Box;
    desc.dimensions = glm::vec3(1.0f);
    desc.position = glm::vec3(0.0f, 10.0f, 0.0f);
    desc.mass = 1.0f;

    IPhysicsBody* body = system->CreateBody(desc);
    DT_EXPECT_TRUE(body != nullptr);

    glm::vec3 pos = body->GetPosition();
    DT_EXPECT_TRUE(pos.y == 10.0f);

    // Step physics, object should fall
    for (int i = 0; i < 60; ++i) {
        system->Step(1.0f / 60.0f);
    }

    glm::vec3 newPos = body->GetPosition();
    DT_EXPECT_TRUE(newPos.y < 10.0f); // It fell!

    system->DestroyBody(body);
    system->Shutdown();
}

DT_TEST(PhysicsEngine_Box2D_Initialize)
{
    auto system = PhysicsEngine::CreatePhysicsSystem(PhysicsBackend::Box2D);
    DT_EXPECT_TRUE(system != nullptr);

    bool initResult = system->Initialize();
    DT_EXPECT_TRUE(initResult);

    PhysicsBodyDesc desc;
    desc.bodyType = PhysicsBodyType::Dynamic;
    desc.shapeType = PhysicsShapeType::Box;
    desc.dimensions = glm::vec3(1.0f);
    desc.position = glm::vec3(0.0f, 10.0f, 0.0f);
    desc.mass = 1.0f;

    IPhysicsBody* body = system->CreateBody(desc);
    DT_EXPECT_TRUE(body != nullptr);

    glm::vec3 pos = body->GetPosition();
    DT_EXPECT_TRUE(pos.y == 10.0f);

    for (int i = 0; i < 60; ++i) {
        system->Step(1.0f / 60.0f);
    }

    glm::vec3 newPos = body->GetPosition();
    DT_EXPECT_TRUE(newPos.y < 10.0f); // It fell!

    system->DestroyBody(body);
    system->Shutdown();
}


DT_TEST(PhysicsEngine_Jolt_CastRayAndCastSphere)
{
    auto system = PhysicsEngine::CreatePhysicsSystem(PhysicsBackend::Jolt3D);
    DT_EXPECT_TRUE(system != nullptr);
    DT_EXPECT_TRUE(system->Initialize());

    // Create a static wall at z = 5.0
    PhysicsBodyDesc wallDesc;
    wallDesc.bodyType = PhysicsBodyType::Static;
    wallDesc.shapeType = PhysicsShapeType::Box;
    wallDesc.dimensions = glm::vec3(5.0f, 5.0f, 0.5f); // half-extents, front face is at z = 4.5
    wallDesc.position = glm::vec3(0.0f, 0.0f, 5.0f);
    wallDesc.mass = 0.0f;

    IPhysicsBody* wall = system->CreateBody(wallDesc);
    DT_EXPECT_TRUE(wall != nullptr);

    // 1. Cast Ray from origin (0, 0, 0) along +Z
    RaycastHit rayHit;
    bool raySuccess = system->CastRay(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), 10.0f, rayHit);
    DT_EXPECT_TRUE(raySuccess);
    DT_EXPECT_TRUE(rayHit.hasHit);
    DT_EXPECT_NEAR(rayHit.hitPoint.z, 4.5f, 0.05f);
    DT_EXPECT_NEAR(rayHit.hitNormal.z, -1.0f, 0.05f);

    // 2. Cast Sphere with radius = 0.5 from origin along +Z
    RaycastHit sphereHit;
    bool sphereSuccess = system->CastSphere(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f), 0.5f, 10.0f, sphereHit);
    DT_EXPECT_TRUE(sphereSuccess);
    DT_EXPECT_TRUE(sphereHit.hasHit);
    // Sphere contacts the wall when center is at 4.5 - 0.5 = 4.0
    DT_EXPECT_NEAR(sphereHit.hitPoint.z, 4.0f, 0.05f);

    // 3. Cast Ray into empty space (along -Z)
    RaycastHit missHit;
    bool missSuccess = system->CastRay(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f), 10.0f, missHit);
    DT_EXPECT_TRUE(!missSuccess);
    DT_EXPECT_TRUE(!missHit.hasHit);

    system->DestroyBody(wall);
    system->Shutdown();
}