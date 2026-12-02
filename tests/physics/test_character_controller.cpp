#include "core/TestFramework.h"
#include <physics/PhysicsEngine.h>
#include <physics/IPhysicsSystem.h>
#include <physics/IPhysicsBody.h>
#include <physics/ICharacterController.h>

using namespace lacrima::physics;

DT_TEST(CharacterController_Jolt_SpawnAndFallToGround)
{
    auto system = PhysicsEngine::CreatePhysicsSystem(PhysicsBackend::Jolt3D);
    DT_EXPECT_TRUE(system != nullptr);
    DT_EXPECT_TRUE(system->Initialize());

    // Create a static ground floor at y = -0.5 with thickness 1.0 (top surface at y = 0.0)
    PhysicsBodyDesc floorDesc;
    floorDesc.bodyType = PhysicsBodyType::Static;
    floorDesc.shapeType = PhysicsShapeType::Box;
    floorDesc.dimensions = glm::vec3(20.0f, 0.5f, 20.0f); // half-extents
    floorDesc.position = glm::vec3(0.0f, -0.5f, 0.0f);
    floorDesc.mass = 0.0f;

    IPhysicsBody* floor = system->CreateBody(floorDesc);
    DT_EXPECT_TRUE(floor != nullptr);

    // Create character controller above the ground at y = 2.0
    CharacterControllerDesc charDesc;
    charDesc.position = glm::vec3(0.0f, 2.0f, 0.0f);
    charDesc.radius = 0.3f;
    charDesc.halfHeight = 0.6f;
    charDesc.mass = 70.0f;

    ICharacterController* character = system->CreateCharacterController(charDesc);
    DT_EXPECT_TRUE(character != nullptr);

    // Initially in air
    DT_EXPECT_TRUE(!character->IsOnGround());
    DT_EXPECT_TRUE(character->GetGroundState() == GroundState::InAir);

    // Step physics and character controller to simulate gravity pull
    const float dt = 1.0f / 60.0f;
    for (int frame = 0; frame < 60; ++frame)
    {
        system->Step(dt);
        character->Update(dt, glm::vec3(0.0f, -9.81f, 0.0f));
    }

    // After 1 second of falling, character must be on ground
    DT_EXPECT_TRUE(character->IsOnGround());
    DT_EXPECT_TRUE(character->GetGroundState() == GroundState::OnGround);
    DT_EXPECT_NEAR(character->GetPosition().y, 0.0f, 0.05f);

    system->DestroyCharacterController(character);
    system->DestroyBody(floor);
    system->Shutdown();
}

DT_TEST(CharacterController_Jolt_WalkAndJump)
{
    auto system = PhysicsEngine::CreatePhysicsSystem(PhysicsBackend::Jolt3D);
    DT_EXPECT_TRUE(system != nullptr);
    DT_EXPECT_TRUE(system->Initialize());

    // Create static ground floor
    PhysicsBodyDesc floorDesc;
    floorDesc.bodyType = PhysicsBodyType::Static;
    floorDesc.shapeType = PhysicsShapeType::Box;
    floorDesc.dimensions = glm::vec3(50.0f, 0.5f, 50.0f);
    floorDesc.position = glm::vec3(0.0f, -0.5f, 0.0f);
    floorDesc.mass = 0.0f;

    IPhysicsBody* floor = system->CreateBody(floorDesc);
    DT_EXPECT_TRUE(floor != nullptr);

    CharacterControllerDesc charDesc;
    charDesc.position = glm::vec3(0.0f, 0.0f, 0.0f);
    charDesc.radius = 0.3f;
    charDesc.halfHeight = 0.6f;

    ICharacterController* character = system->CreateCharacterController(charDesc);
    DT_EXPECT_TRUE(character != nullptr);

    const float dt = 1.0f / 60.0f;

    // Settle character on ground
    for (int frame = 0; frame < 10; ++frame)
    {
        system->Step(dt);
        character->Update(dt, glm::vec3(0.0f, -9.81f, 0.0f));
    }
    DT_EXPECT_TRUE(character->IsOnGround());

    // Walk along +X with 4.0 m/s
    glm::vec3 walkVelocity(4.0f, 0.0f, 0.0f);
    character->SetLinearVelocity(walkVelocity);

    for (int frame = 0; frame < 30; ++frame) // 0.5s of walking = ~2.0m traveled
    {
        character->SetLinearVelocity(walkVelocity);
        system->Step(dt);
        character->Update(dt, glm::vec3(0.0f, -9.81f, 0.0f));
    }

    // Verify horizontal movement occurred while staying grounded
    glm::vec3 movedPos = character->GetPosition();
    DT_EXPECT_TRUE(movedPos.x > 1.5f);
    DT_EXPECT_NEAR(movedPos.y, 0.0f, 0.05f);
    DT_EXPECT_TRUE(character->IsOnGround());

    // Test Jump
    character->Jump(6.0f);
    DT_EXPECT_TRUE(character->GetLinearVelocity().y > 5.0f);

    // Simulate 5 frames in air
    for (int frame = 0; frame < 5; ++frame)
    {
        system->Step(dt);
        character->Update(dt, glm::vec3(0.0f, -9.81f, 0.0f));
    }

    // Must be in air and above ground
    DT_EXPECT_TRUE(character->GetPosition().y > 0.1f);

    system->DestroyCharacterController(character);
    system->DestroyBody(floor);
    system->Shutdown();
}
