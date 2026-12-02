#include "TestFramework.h"
#include "simulation/spatial/TransformComponent.h"
#include "simulation/spatial/SpringArmComponent.h"
#include "simulation/spatial/SpringArmSystem.h"
#include "runtime/EntityAllocator.h"
#include "physics/PhysicsEngine.h"
#include "physics/IPhysicsSystem.h"
#include "physics/IPhysicsBody.h"

using namespace lacrima;
using namespace lacrima::sim;
using namespace lacrima::physics;

DT_TEST(SpringArm_CalculatesOrbitPositionWithoutObstacle)
{
    EntityAllocator entities;
    ComponentArray<Entity, TransformComponent> transforms;
    ComponentArray<Entity, SpringArmComponent> springArms;

    Entity character = entities.Create();
    TransformComponent tc;
    tc.x = 0.0f;
    tc.y = 0.0f;
    tc.z = 0.0f;
    transforms.Add(character, tc);

    SpringArmComponent arm;
    arm.targetArmLength = 4.0f;
    arm.currentArmLength = 4.0f;
    arm.targetOffset = Vec3(0.0f, 1.6f, 0.0f);
    arm.targetYaw = 0.0f;
    arm.targetPitch = 0.0f;
    arm.currentYaw = 0.0f;
    arm.currentPitch = 0.0f;
    arm.enableCameraLag = false; // instantaneous for precise test
    arm.doCollisionTest = false;
    springArms.Add(character, arm);

    SpringArmSystem::Update(0.016f, transforms, springArms, nullptr);

    SpringArmComponent* updatedArm = springArms.Get(character);
    DT_EXPECT_TRUE(updatedArm != nullptr);

    // Look at target should be character pivot: (0, 1.6, 0)
    DT_EXPECT_NEAR(updatedArm->computedLookAtTarget.x, 0.0f, 0.01f);
    DT_EXPECT_NEAR(updatedArm->computedLookAtTarget.y, 1.6f, 0.01f);
    DT_EXPECT_NEAR(updatedArm->computedLookAtTarget.z, 0.0f, 0.01f);

    // Camera sits 4.0m behind character along -forward (which is -Z)
    DT_EXPECT_NEAR(updatedArm->computedCameraPosition.x, 0.0f, 0.01f);
    DT_EXPECT_NEAR(updatedArm->computedCameraPosition.y, 1.6f, 0.01f);
    DT_EXPECT_NEAR(updatedArm->computedCameraPosition.z, -4.0f, 0.01f);
}

DT_TEST(SpringArm_RetractsArmWhenWallHits)
{
    auto physics = PhysicsEngine::CreatePhysicsSystem(PhysicsBackend::Jolt3D);
    DT_EXPECT_TRUE(physics != nullptr);
    DT_EXPECT_TRUE(physics->Initialize());

    // Place a static wall right behind the player at z = -2.0
    // Wall front face will be at z = -1.8
    PhysicsBodyDesc wallDesc;
    wallDesc.bodyType = PhysicsBodyType::Static;
    wallDesc.shapeType = PhysicsShapeType::Box;
    wallDesc.dimensions = glm::vec3(5.0f, 5.0f, 0.2f);
    wallDesc.position = glm::vec3(0.0f, 1.6f, -2.0f);
    wallDesc.mass = 0.0f;

    IPhysicsBody* wall = physics->CreateBody(wallDesc);
    DT_EXPECT_TRUE(wall != nullptr);

    EntityAllocator entities;
    ComponentArray<Entity, TransformComponent> transforms;
    ComponentArray<Entity, SpringArmComponent> springArms;

    Entity character = entities.Create();
    TransformComponent tc;
    tc.x = 0.0f;
    tc.y = 0.0f;
    tc.z = 0.0f;
    transforms.Add(character, tc);

    SpringArmComponent arm;
    arm.targetArmLength = 5.0f; // Would normally go to z = -5.0, but wall is at z = -2.0!
    arm.currentArmLength = 5.0f;
    arm.targetOffset = Vec3(0.0f, 1.6f, 0.0f);
    arm.targetYaw = 0.0f;
    arm.targetPitch = 0.0f;
    arm.currentYaw = 0.0f;
    arm.currentPitch = 0.0f;
    arm.enableCameraLag = false;
    arm.doCollisionTest = true;
    arm.probeRadius = 0.2f;
    arm.collisionPadding = 0.1f;
    springArms.Add(character, arm);

    // Update with real Jolt physics
    SpringArmSystem::Update(0.016f, transforms, springArms, physics.get());

    SpringArmComponent* updatedArm = springArms.Get(character);
    DT_EXPECT_TRUE(updatedArm != nullptr);

    // The arm MUST have retracted to before the wall (around z >= -1.8)
    DT_EXPECT_TRUE(updatedArm->currentArmLength < 2.2f);
    DT_EXPECT_TRUE(updatedArm->computedCameraPosition.z > -2.0f);

    physics->DestroyBody(wall);
    physics->Shutdown();
}