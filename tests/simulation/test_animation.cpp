#include "TestFramework.h"
#include "simulation/animation/AnimationSystem.h"
#include "simulation/animation/VisualComponent.h"
#include "simulation/sprite/SpriteAnimation.h"
#include "simulation/sprite/SpriteAnimationSystem.h"
#include "core/containers/ComponentArray.h"
#include "runtime/Entity.h"

using namespace lacrima;
using namespace lacrima::sim;

namespace lacrima::test
{
    DT_TEST(AnimationSystem_StepAdvancesFrameBasedOnSpeed)
    {
        ComponentArray<Entity, VisualComponent> visuals;
        
        Entity e1 { 1, 1 };
        VisualComponent v1;
        v1.totalFrames = 4;
        v1.framesPerRow = 4;
        v1.playbackSpeed = 2.0f; // 2 frames per second
        v1.currentFrame = 0.0f;
        v1.isLooping = true;
        
        visuals.Add(e1, v1);
        
        AnimationSystem::StepAnimations(0.5f, visuals);
        
        VisualComponent* out = visuals.Get(e1);
        DT_EXPECT_TRUE(out != nullptr);
        DT_EXPECT_NEAR(out->currentFrame, 1.0f, 0.001f);
        
        AnimationSystem::StepAnimations(1.0f, visuals);
        DT_EXPECT_NEAR(out->currentFrame, 3.0f, 0.001f);
    }

    DT_TEST(AnimationSystem_LoopsCorrectly)
    {
        ComponentArray<Entity, VisualComponent> visuals;
        
        Entity e1 { 1, 1 };
        VisualComponent v1;
        v1.totalFrames = 4;
        v1.framesPerRow = 4;
        v1.playbackSpeed = 4.0f;
        v1.currentFrame = 3.5f;
        v1.isLooping = true;
        
        visuals.Add(e1, v1);
        
        AnimationSystem::StepAnimations(0.25f, visuals); // Advance 1 frame
        
        VisualComponent* out = visuals.Get(e1);
        DT_EXPECT_NEAR(out->currentFrame, 0.5f, 0.001f); // 3.5 + 1.0 = 4.5 -> modulo 4 -> 0.5
    }

    DT_TEST(AnimationSystem_ClampsAtEndIfNotLooping)
    {
        ComponentArray<Entity, VisualComponent> visuals;
        
        Entity e1 { 1, 1 };
        VisualComponent v1;
        v1.totalFrames = 4;
        v1.framesPerRow = 4;
        v1.playbackSpeed = 4.0f;
        v1.currentFrame = 2.0f;
        v1.isLooping = false;
        
        visuals.Add(e1, v1);
        
        AnimationSystem::StepAnimations(1.0f, visuals); // Advance 4 frames
        
        VisualComponent* out = visuals.Get(e1);
        DT_EXPECT_NEAR(out->currentFrame, 3.0f, 0.001f); // Should clamp to max frame index (3)
    }
}

namespace lacrima::test
{
    DT_TEST(SpriteAnimationPlayer_LoopsBySimulationTime)
    {
        SpriteAnimationClip clip;
        clip.id = StringID("idle");
        clip.firstFrame = 4;
        clip.frameCount = 3;
        clip.framesPerSecond = 10.0f;
        clip.looping = true;

        SpriteAnimationPlayer player;
        player.Play(clip);
        player.Advance(clip, 0.25f);

        DT_EXPECT_EQ(player.frame, 6u);
        DT_EXPECT_TRUE(!player.finished);

        player.Advance(clip, 0.10f);
        DT_EXPECT_EQ(player.frame, 4u);
    }

    DT_TEST(SpriteAnimationSystem_AppliesAtlasUVs)
    {
        SpriteAnimationClip clip;
        clip.id = StringID("soldier");
        clip.atlasTexture = StringID("soldier_atlas");
        clip.firstFrame = 4;
        clip.frameCount = 4;
        clip.atlasColumns = 4;
        clip.atlasRows = 2;
        clip.framesPerSecond = 4.0f;

        Sprite2DComponent sprite;
        SpriteAnimationPlayer player;
        SpriteAnimationSystem::Step(sprite, player, clip, 0.25f);

        DT_EXPECT_EQ(sprite.textureAsset, StringID("soldier_atlas"));
        DT_EXPECT_NEAR(sprite.uv.u, 0.25f, 0.001f);
        DT_EXPECT_NEAR(sprite.uv.v, 0.5f, 0.001f);
        DT_EXPECT_NEAR(sprite.uv.width, 0.25f, 0.001f);
        DT_EXPECT_NEAR(sprite.uv.height, 0.5f, 0.001f);
    }

    DT_TEST(SpriteAnimationPlayer_StopsAtLastFrame)
    {
        SpriteAnimationClip clip;
        clip.id = StringID("death");
        clip.firstFrame = 0;
        clip.frameCount = 3;
        clip.framesPerSecond = 10.0f;
        clip.looping = false;

        SpriteAnimationPlayer player;
        player.Play(clip);
        player.Advance(clip, 0.35f);

        DT_EXPECT_EQ(player.frame, 2u);
        DT_EXPECT_TRUE(player.finished);
    }
}
