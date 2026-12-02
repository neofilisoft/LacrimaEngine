// Copyright Neofilisoft. All Rights Reserved.
// test_skeletal_mesh.cpp - Unit tests for Step 3: Skeletal Animation & GPU Skinning
//
// Tests:
//   1. Skeleton bone hierarchy and inverse bind pose computation
//   2. AnimationClip keyframe sampling (position lerp, rotation slerp)
//   3. AnimationPose skin matrix computation (identity bind pose -> identity skin)
//   4. SkeletalAnimationSystem advancing time and computing bone palette
//   5. CrossFader transition from one clip to another

#include "TestFramework.h"
#include "simulation/animation/Bone.h"
#include "simulation/animation/Skeleton.h"
#include "simulation/animation/AnimationClip.h"
#include "simulation/animation/AnimationPose.h"
#include "simulation/animation/AnimBlender.h"
#include "simulation/animation/SkeletalMeshComponent.h"
#include "simulation/animation/SkeletalAnimationSystem.h"
#include "simulation/animation/ControlRig.h"
#include "core/containers/ComponentArray.h"
#include "runtime/Entity.h"
#include <cmath>
#include <memory>

using namespace lacrima;
using namespace lacrima::sim;

namespace lacrima::test
{
    // -------------------------------------------------------------------------
    // Helper: build a simple 2-bone chain skeleton (root + child)
    // -------------------------------------------------------------------------
    static std::shared_ptr<Skeleton> MakeTwoBoneSkeleton()
    {
        auto skeleton = std::make_shared<Skeleton>();

        Bone root;
        root.name              = "Root";
        root.parentIndex       = -1;
        root.localBindPosition = Vec3(0.0f, 0.0f, 0.0f);
        root.localBindRotation = Quat(0.0f, 0.0f, 0.0f, 1.0f);
        root.localBindScale    = Vec3(1.0f, 1.0f, 1.0f);
        skeleton->AddBone(root);

        Bone child;
        child.name              = "Spine";
        child.parentIndex       = 0;
        child.localBindPosition = Vec3(0.0f, 1.0f, 0.0f); // 1 unit above root
        child.localBindRotation = Quat(0.0f, 0.0f, 0.0f, 1.0f);
        child.localBindScale    = Vec3(1.0f, 1.0f, 1.0f);
        skeleton->AddBone(child);

        skeleton->BakeInverseBindPoses();
        return skeleton;
    }

    // -------------------------------------------------------------------------
    // TEST 1: Skeleton BoneCount and name lookup
    // -------------------------------------------------------------------------
    DT_TEST(Skeleton_BoneCountAndNameLookup)
    {
        auto skeleton = MakeTwoBoneSkeleton();

        DT_ASSERT_EQ(skeleton->BoneCount(), static_cast<usize>(2));
        DT_ASSERT_EQ(skeleton->FindBone("Root"), 0);
        DT_ASSERT_EQ(skeleton->FindBone("Spine"), 1);
        DT_ASSERT_EQ(skeleton->FindBone("NonExistent"), -1);
    }

    // -------------------------------------------------------------------------
    // TEST 2: Inverse bind pose for root in identity pose = identity matrix
    //         (root at origin with identity rotation -> global = identity -> inverse = identity)
    // -------------------------------------------------------------------------
    DT_TEST(Skeleton_InverseBindPoseRootIsIdentity)
    {
        auto skeleton = MakeTwoBoneSkeleton();

        const Mat4& inv = skeleton->GetBone(0).inverseBindPose;
        // Diagonal should be 1, translation should be 0
        DT_ASSERT(std::abs(inv.m[0] - 1.0f) < 1e-4f);
        DT_ASSERT(std::abs(inv.m[5] - 1.0f) < 1e-4f);
        DT_ASSERT(std::abs(inv.m[10] - 1.0f) < 1e-4f);
        DT_ASSERT(std::abs(inv.m[12]) < 1e-4f);
        DT_ASSERT(std::abs(inv.m[13]) < 1e-4f);
        DT_ASSERT(std::abs(inv.m[14]) < 1e-4f);
    }

    // -------------------------------------------------------------------------
    // TEST 3: AnimationClip position sampling - linear interpolation
    // -------------------------------------------------------------------------
    DT_TEST(AnimationClip_PositionKeyframeLerp)
    {
        AnimationClip clip;
        clip.name     = "Walk";
        clip.duration = 1.0f;
        clip.isLooping = true;

        BoneTrack& track = clip.GetOrCreateTrack(0);
        track.positionKeys.push_back({0.0f, Vec3(0.0f, 0.0f, 0.0f)});
        track.positionKeys.push_back({1.0f, Vec3(2.0f, 0.0f, 0.0f)});

        const Vec3 pos = track.SamplePosition(0.5f);
        DT_ASSERT(std::abs(pos.x - 1.0f) < 1e-4f);
        DT_ASSERT(std::abs(pos.y) < 1e-4f);
    }

    // -------------------------------------------------------------------------
    // TEST 4: AnimationPose bind-pose skin matrices = identity (bind pose only)
    //         When the current pose == bind pose, SkinMatrix_i = GlobalBind * InvBind = I
    // -------------------------------------------------------------------------
    DT_TEST(AnimationPose_BindPoseSkinMatricesAreIdentity)
    {
        auto skeleton = MakeTwoBoneSkeleton();

        AnimationPose pose;
        pose.Initialize(skeleton->BoneCount());
        pose.ResetToBindPose(*skeleton);

        std::vector<Mat4> skinMatrices;
        pose.ComputeSkinMatrices(*skeleton, skinMatrices);

        DT_ASSERT_EQ(skinMatrices.size(), static_cast<usize>(2));
        // Each skin matrix in bind pose should be identity
        for (const Mat4& m : skinMatrices)
        {
            DT_ASSERT(std::abs(m.m[0]  - 1.0f) < 1e-3f);
            DT_ASSERT(std::abs(m.m[5]  - 1.0f) < 1e-3f);
            DT_ASSERT(std::abs(m.m[10] - 1.0f) < 1e-3f);
            DT_ASSERT(std::abs(m.m[12]) < 1e-3f);
            DT_ASSERT(std::abs(m.m[13]) < 1e-3f);
            DT_ASSERT(std::abs(m.m[14]) < 1e-3f);
        }
    }

    // -------------------------------------------------------------------------
    // TEST 5: SkeletalAnimationSystem advances animationTime each tick
    // -------------------------------------------------------------------------
    DT_TEST(SkeletalAnimationSystem_AdvancesAnimationTime)
    {
        auto skeleton = MakeTwoBoneSkeleton();

        // Build a simple idle clip (no tracks needed - just checking time advance)
        AnimationClip idleClip;
        idleClip.name = "Idle";
        idleClip.duration = 2.0f;
        idleClip.isLooping = true;

        ComponentArray<Entity, SkeletalMeshComponent> skeletalMeshes;
        Entity e{1, 1};
        SkeletalMeshComponent& smc = skeletalMeshes.Add(e);
        smc.skeleton = skeleton;
        smc.clips.push_back(idleClip);
        smc.activeClipIndex = 0;
        smc.isPlaying = true;
        smc.playbackSpeed = 1.0f;
        smc.animationTime = 0.0f;
        smc.Initialize();

        const f32 dt = 0.016f; // ~60 FPS tick
        SkeletalAnimationSystem::Update(dt, skeletalMeshes);

        const SkeletalMeshComponent* result = skeletalMeshes.Get(e);
        DT_ASSERT(result != nullptr);
        DT_ASSERT(std::abs(result->animationTime - dt) < 1e-5f);
        DT_ASSERT_EQ(result->boneMatrices.size(), static_cast<usize>(2));
    }

    DT_TEST(ControlRig_AppliesFullBodyBoneOverridesAfterAnimation)
    {
        auto skeleton = MakeTwoBoneSkeleton();
        AnimationPose pose;
        pose.Initialize(skeleton->BoneCount());
        pose.ResetToBindPose(*skeleton);

        ControlRig rig;
        RigControl spineControl{};
        spineControl.boneName = "Spine";
        spineControl.translationOffset = Vec3(0.0f, 0.5f, 0.0f);
        spineControl.rotationOffset = Quat::FromAxisAngle(Vec3(0.0f, 0.0f, 1.0f), 1.5707963f);
        spineControl.weight = 1.0f;
        DT_ASSERT(rig.SetControl(spineControl));

        rig.Evaluate(*skeleton, pose);
        DT_EXPECT_NEAR(pose.LocalPosition(1).y, 1.5f, 0.001f);
        DT_EXPECT_TRUE(std::abs(pose.LocalRotation(1).z) > 0.6f);

        std::vector<Mat4> palette;
        pose.ComputeSkinMatrices(*skeleton, palette);
        DT_EXPECT_EQ(palette.size(), static_cast<usize>(2));
        DT_EXPECT_TRUE(rig.RemoveControl("Spine"));
        DT_EXPECT_TRUE(!rig.RemoveControl("Spine"));
    }
}
