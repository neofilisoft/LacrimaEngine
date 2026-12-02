#include "TestFramework.h"

#include "core/animation/Bone.h"
#include "core/animation/Skeleton.h"
#include "core/animation/AnimationClip.h"
#include "core/animation/AnimationPose.h"
#include "core/animation/AnimBlender.h"

using namespace lacrima;
using namespace lacrima::anim;

DT_TEST(AnimationCore_SkeletonHierarchyAndInverseBindPose)
{
    Skeleton skeleton;
    i32 root = skeleton.AddBone("Root", kInvalidBoneIndex, Vec3(0, 0, 0), Quat(0, 0, 0, 1), Vec3(1, 1, 1));
    i32 spine = skeleton.AddBone("Spine", root, Vec3(0, 1, 0), Quat(0, 0, 0, 1), Vec3(1, 1, 1));
    i32 head = skeleton.AddBone("Head", spine, Vec3(0, 1, 0), Quat(0, 0, 0, 1), Vec3(1, 1, 1));

    DT_EXPECT_EQ(skeleton.GetBoneCount(), static_cast<u32>(3));
    DT_EXPECT_EQ(skeleton.FindBoneIndex("Spine"), spine);
    DT_EXPECT_EQ(skeleton.FindBoneIndex("Head"), head);

    const Bone* headBone = skeleton.GetBone(head);
    DT_EXPECT_TRUE(headBone != nullptr);

    // Global position of head in bind pose should be (0, 2, 0)
    DT_EXPECT_NEAR(headBone->globalBindPose.m[13], 2.0f, 0.001f);

    // Multiplying globalBindPose by inverseBindPose should yield Identity matrix
    Mat4 shouldBeIdentity = headBone->globalBindPose * headBone->inverseBindPose;
    DT_EXPECT_NEAR(shouldBeIdentity.m[0], 1.0f, 0.001f);
    DT_EXPECT_NEAR(shouldBeIdentity.m[5], 1.0f, 0.001f);
    DT_EXPECT_NEAR(shouldBeIdentity.m[10], 1.0f, 0.001f);
    DT_EXPECT_NEAR(shouldBeIdentity.m[15], 1.0f, 0.001f);
    DT_EXPECT_NEAR(shouldBeIdentity.m[13], 0.0f, 0.001f);
}

DT_TEST(AnimationCore_KeyframeSamplingWithInterpolation)
{
    AnimationClip clip;
    clip.SetName("WalkTest");
    clip.SetDuration(2.0f);

    BoneTrack track;
    track.boneIndex = 0;
    track.boneName = "Root";

    track.positions.push_back({0.0f, Vec3(0.0f, 0.0f, 0.0f)});
    track.positions.push_back({2.0f, Vec3(10.0f, 20.0f, 30.0f)});

    Quat q0(0.0f, 0.0f, 0.0f, 1.0f);
    Quat q1 = Quat::FromAxisAngle(Vec3(0, 1, 0), math::kPi * 0.5f); // 90 deg around Y
    track.rotations.push_back({0.0f, q0});
    track.rotations.push_back({2.0f, q1});

    clip.AddTrack(track);

    Vec3 outPos;
    Quat outRot;
    Vec3 outScale;

    // Sample at t = 1.0s (exact halfway)
    bool sampled = clip.SampleBone(0, 1.0f, outPos, outRot, outScale);
    DT_EXPECT_TRUE(sampled);
    DT_EXPECT_NEAR(outPos.x, 5.0f, 0.001f);
    DT_EXPECT_NEAR(outPos.y, 10.0f, 0.001f);
    DT_EXPECT_NEAR(outPos.z, 15.0f, 0.001f);

    // Halfway rotation should be 45 deg around Y
    Quat expectedHalf = Quat::FromAxisAngle(Vec3(0, 1, 0), math::kPi * 0.25f);
    DT_EXPECT_NEAR(outRot.y, expectedHalf.y, 0.01f);
    DT_EXPECT_NEAR(outRot.w, expectedHalf.w, 0.01f);
}

DT_TEST(AnimationCore_PoseSkinningPaletteComputation)
{
    Skeleton skeleton;
    i32 root = skeleton.AddBone("Root", kInvalidBoneIndex, Vec3(0, 0, 0), Quat(0, 0, 0, 1), Vec3(1, 1, 1));
    i32 arm = skeleton.AddBone("Arm", root, Vec3(2, 0, 0), Quat(0, 0, 0, 1), Vec3(1, 1, 1));

    AnimationPose pose;
    pose.ResetToBindPose(skeleton);

    // In bind pose, skinning palette for all bones must be Identity
    const Mat4& rootSkin = pose.GetSkinningMatrix(root);
    DT_EXPECT_NEAR(rootSkin.m[0], 1.0f, 0.001f);
    DT_EXPECT_NEAR(rootSkin.m[5], 1.0f, 0.001f);
    DT_EXPECT_NEAR(rootSkin.m[10], 1.0f, 0.001f);
    DT_EXPECT_NEAR(rootSkin.m[15], 1.0f, 0.001f);
    DT_EXPECT_NEAR(rootSkin.m[12], 0.0f, 0.001f);

    const Mat4& armSkin = pose.GetSkinningMatrix(arm);
    DT_EXPECT_NEAR(armSkin.m[12], 0.0f, 0.001f); // offset cancelled by inverse bind pose!
}

DT_TEST(AnimationCore_BlendSpace1DTransitions)
{
    Skeleton skeleton;
    skeleton.AddBone("Root", kInvalidBoneIndex, Vec3(0, 0, 0), Quat(0, 0, 0, 1), Vec3(1, 1, 1));

    AnimationClip idleClip;
    idleClip.SetDuration(1.0f);
    BoneTrack idleTrack;
    idleTrack.boneIndex = 0;
    idleTrack.positions.push_back({0.0f, Vec3(0, 0, 0)});
    idleClip.AddTrack(idleTrack);

    AnimationClip runClip;
    runClip.SetDuration(1.0f);
    BoneTrack runTrack;
    runTrack.boneIndex = 0;
    runTrack.positions.push_back({0.0f, Vec3(0, 0, 10)});
    runClip.AddTrack(runTrack);

    BlendSpace1D blendSpace;
    blendSpace.AddSample(0.0f, &idleClip);
    blendSpace.AddSample(10.0f, &runClip);

    AnimationPose outPose(1);
    // Evaluate at parameter = 5.0 (50% blend between idle and run)
    blendSpace.Evaluate(5.0f, 0.0f, outPose);

    const auto& local = outPose.GetLocalTransform(0);
    DT_EXPECT_NEAR(local.translation.z, 5.0f, 0.001f); // 50% between 0 and 10
}