// Copyright Neofilisoft. All Rights Reserved.
// ---------------------------------------------------------------------------
// test_vehicle_footik.cpp - Step 6 unit tests
//
// Tests:
//   A. IVehicleController interface - VehicleDesc build, lifecycle (create/destroy)
//   B. 4-wheel car: spawn, driver input, simulate, read back speed
//   C. FootIKSystem: 2-bone IK solver math (unit test without physics)
//   D. FootIKSystem: ground-contact blend weight management
// ---------------------------------------------------------------------------
#include "core/TestFramework.h"
#include <physics/PhysicsEngine.h>
#include <physics/IPhysicsSystem.h>
#include <physics/IVehicleController.h>
#include "simulation/animation/FootIKSystem.h"
#include "simulation/animation/FootIKComponent.h"
#include "simulation/animation/SkeletalMeshComponent.h"
#include "simulation/world/SimulationWorld.h"

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/norm.hpp>
#include <cmath>

using namespace lacrima;
using namespace lacrima::physics;
using namespace lacrima::sim;

// =============================================================================
// A. Vehicle lifecycle tests
// =============================================================================

DT_TEST(Vehicle_CreateAndDestroy)
{
    auto system = PhysicsEngine::CreatePhysicsSystem(PhysicsBackend::Jolt3D);
    DT_EXPECT_TRUE(system != nullptr);
    DT_EXPECT_TRUE(system->Initialize());

    VehicleDesc desc{};
    desc.position    = glm::vec3(0.0f, 1.0f, 0.0f);
    desc.halfExtents = glm::vec3(1.0f, 0.35f, 2.2f);
    desc.mass        = 1200.0f;
    desc.differentialType = 1; // RWD

    // 4-wheel standard layout
    auto makeWheel = [](float x, float z, bool steer) {
        WheelDesc w{};
        w.positionLocal = glm::vec3(x, -0.35f, z);
        w.canSteer      = steer;
        return w;
    };
    desc.wheels.push_back(makeWheel( 0.9f,  1.65f, true));
    desc.wheels.push_back(makeWheel(-0.9f,  1.65f, true));
    desc.wheels.push_back(makeWheel( 0.9f, -1.65f, false));
    desc.wheels.push_back(makeWheel(-0.9f, -1.65f, false));

    IVehicleController* vc = system->CreateVehicleController(desc);
    DT_EXPECT_TRUE(vc != nullptr);
    DT_EXPECT_EQ(vc->GetWheelCount(), 4u);

    // Initial position should be near spawn point
    glm::vec3 pos = vc->GetPosition();
    DT_EXPECT_TRUE(std::abs(pos.x) < 0.5f);
    DT_EXPECT_TRUE(std::abs(pos.z) < 0.5f);

    system->DestroyVehicleController(vc);
    system->Shutdown();
}

DT_TEST(Vehicle_DriverInputAndStep)
{
    auto system = PhysicsEngine::CreatePhysicsSystem(PhysicsBackend::Jolt3D);
    DT_EXPECT_TRUE(system != nullptr);
    DT_EXPECT_TRUE(system->Initialize());

    // Create ground floor
    PhysicsBodyDesc floorDesc{};
    floorDesc.bodyType  = PhysicsBodyType::Static;
    floorDesc.shapeType = PhysicsShapeType::Box;
    floorDesc.dimensions = glm::vec3(50.0f, 0.5f, 50.0f);
    floorDesc.position   = glm::vec3(0.0f, -0.5f, 0.0f);
    system->CreateBody(floorDesc);

    VehicleDesc desc{};
    desc.position    = glm::vec3(0.0f, 1.0f, 0.0f);
    desc.halfExtents = glm::vec3(1.0f, 0.35f, 2.2f);
    desc.mass        = 1200.0f;
    desc.maxEngineTorque = 500.0f;
    desc.differentialType = 1;

    auto makeWheel = [](float x, float z, bool steer, bool hand) {
        WheelDesc w{};
        w.positionLocal = glm::vec3(x, -0.35f, z);
        w.canSteer  = steer;
        w.handBrake = hand;
        w.maxHandBrakeTorque = hand ? 4000.0f : 0.0f;
        return w;
    };
    desc.wheels.push_back(makeWheel( 0.9f,  1.65f, true,  false));
    desc.wheels.push_back(makeWheel(-0.9f,  1.65f, true,  false));
    desc.wheels.push_back(makeWheel( 0.9f, -1.65f, false, true));
    desc.wheels.push_back(makeWheel(-0.9f, -1.65f, false, true));

    IVehicleController* vc = system->CreateVehicleController(desc);
    DT_EXPECT_TRUE(vc != nullptr);

    // Apply full forward throttle
    vc->SetDriverInput(1.0f, 0.0f, 0.0f, 0.0f);

    // Step physics for 2 seconds (60 steps at 1/30s each)
    const float dt = 1.0f / 30.0f;
    for (int i = 0; i < 60; ++i)
    {
        vc->Step(dt);       // feed inputs to WheeledVehicleController
        system->Step(dt);   // advance Jolt physics
    }

    // Vehicle should have accelerated forward (speed > 0)
    float speedKmh = vc->GetSpeedKmh();
    DT_EXPECT_TRUE(speedKmh > 0.5f); // at least 0.5 km/h after 2s of full throttle

    system->DestroyVehicleController(vc);
    system->Shutdown();
}

// =============================================================================
// B. FootIK math tests (pure math, no physics system needed)
// =============================================================================

DT_TEST(FootIK_TwoBoneSolver_ReachableTarget)
{
    // Straight leg: thigh at (0,2,0), knee at (0,1,0), ankle at (0,0,0)
    // L1=1, L2=1, total reach = 2m
    // Target at (0, 0, 0) -> ankle already at target (no movement needed)
    glm::vec3 thigh(0.0f, 2.0f, 0.0f);
    glm::vec3 knee (0.0f, 1.0f, 0.0f);
    glm::vec3 ankle(0.0f, 0.0f, 0.0f);
    glm::vec3 target(0.0f, 0.0f, 0.0f);
    glm::vec3 bendHint(0.0f, 0.0f, 1.0f); // forward

    glm::vec3 solvedKnee, solvedAnkle;
    bool ok = FootIKSystem::SolveTwoBone(thigh, knee, ankle, target, bendHint,
                                          solvedKnee, solvedAnkle);

    // Solver should succeed
    DT_EXPECT_TRUE(ok);
    // Ankle should be at (or very near) target
    float err = glm::length(solvedAnkle - target);
    DT_EXPECT_TRUE(err < 0.01f);
}

DT_TEST(FootIK_TwoBoneSolver_RaisedTarget)
{
    // Leg: thigh(0,2,0), knee(0,1,0), ankle(0,0,0), target(0,0.5,0)
    // Ground is higher than bind pose ankle -> foot should lift up
    glm::vec3 thigh(0.0f, 2.0f, 0.0f);
    glm::vec3 knee (0.0f, 1.0f, 0.0f);
    glm::vec3 ankle(0.0f, 0.0f, 0.0f);
    glm::vec3 target(0.0f, 0.5f, 0.0f);
    glm::vec3 bendHint(0.0f, 0.0f, 1.0f);

    glm::vec3 solvedKnee, solvedAnkle;
    bool ok = FootIKSystem::SolveTwoBone(thigh, knee, ankle, target, bendHint,
                                          solvedKnee, solvedAnkle);
    DT_EXPECT_TRUE(ok);

    // Solved ankle should be near target
    float err = glm::length(solvedAnkle - target);
    DT_EXPECT_TRUE(err < 0.01f);

    // Knee should still be between thigh and ankle (y between 2.0 and 0.5)
    DT_EXPECT_TRUE(solvedKnee.y > 0.5f && solvedKnee.y < 2.0f);
}

DT_TEST(FootIK_TwoBoneSolver_LengthConservation)
{
    // Verify that L1 and L2 are conserved after solving
    glm::vec3 thigh(0.0f, 2.0f, 0.0f);
    glm::vec3 knee (0.0f, 1.0f, 0.2f); // slight offset to test 3D
    glm::vec3 ankle(0.0f, 0.0f, 0.0f);
    glm::vec3 target(0.3f, 0.3f, 0.1f);
    glm::vec3 bendHint(0.0f, 0.0f, 1.0f);

    float L1 = glm::length(knee  - thigh);
    float L2 = glm::length(ankle - knee);

    glm::vec3 solvedKnee, solvedAnkle;
    FootIKSystem::SolveTwoBone(thigh, knee, ankle, target, bendHint,
                                solvedKnee, solvedAnkle);

    // Bone lengths must be conserved
    float L1_solved = glm::length(solvedKnee  - thigh);
    float L2_solved = glm::length(solvedAnkle - solvedKnee);

    DT_EXPECT_TRUE(std::abs(L1_solved - L1) < 0.01f);
    DT_EXPECT_TRUE(std::abs(L2_solved - L2) < 0.01f);
}

DT_TEST(FootIK_TwoBoneSolver_FullStretch)
{
    // Target far beyond reach -> solver clamps to max reach
    glm::vec3 thigh(0.0f, 2.0f, 0.0f);
    glm::vec3 knee (0.0f, 1.0f, 0.0f);
    glm::vec3 ankle(0.0f, 0.0f, 0.0f);
    glm::vec3 target(0.0f, -5.0f, 0.0f); // 5m below root - beyond L1+L2=2m
    glm::vec3 bendHint(0.0f, 0.0f, 1.0f);

    glm::vec3 solvedKnee, solvedAnkle;
    // Should not crash, returns false for fully stretched
    bool ok = FootIKSystem::SolveTwoBone(thigh, knee, ankle, target, bendHint,
                                          solvedKnee, solvedAnkle);
    DT_EXPECT_TRUE(!ok); // full stretch = no unique solution

    // But ankle should be clamped at roughly max reach from thigh
    float dist = glm::length(solvedAnkle - thigh);
    DT_EXPECT_TRUE(dist <= 2.0f + 0.01f);
}

// =============================================================================
// C. VehicleComponent parameters propagate correctly
// =============================================================================

DT_TEST(VehicleComponent_DefaultCarDescHasFourWheels)
{
    VehicleComponent vc{};
    vc.halfExtents      = glm::vec3(1.0f, 0.35f, 2.2f);
    vc.mass             = 1500.0f;
    vc.maxEngineTorque  = 500.0f;
    vc.differentialType = 1;
    vc.wheelCount       = 4;

    VehicleDesc desc = VehicleSystem::BuildDefaultCarDesc(
        vc, glm::vec3(0.0f, 1.0f, 0.0f), glm::quat(1,0,0,0));

    DT_EXPECT_EQ(static_cast<u32>(desc.wheels.size()), 4u);
    DT_EXPECT_TRUE(std::abs(desc.mass - 1500.0f) < 0.01f);

    // Front two wheels should be steerable
    DT_EXPECT_TRUE(desc.wheels[0].canSteer);
    DT_EXPECT_TRUE(desc.wheels[1].canSteer);
    // Rear two should not steer but should have handbrake
    DT_EXPECT_TRUE(!desc.wheels[2].canSteer);
    DT_EXPECT_TRUE(!desc.wheels[3].canSteer);
    DT_EXPECT_TRUE(desc.wheels[2].handBrake);
    DT_EXPECT_TRUE(desc.wheels[3].handBrake);
}
