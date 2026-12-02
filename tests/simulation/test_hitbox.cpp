#include "TestFramework.h"
#include "simulation/action/HitboxManager.h"
#include "core/string/StringID.h"

using namespace lacrima;
using namespace lacrima::action;

DT_TEST(HitboxManager_DetectsSphereCollision)
{
    HitboxManager mgr;

    HitboxComponent hit;
    hit.boneName = StringID("fist_R");
    hit.radius = 1.0f;
    hit.damage = 25.0f;
    hit.activeFrames = 3;
    hit.isActive = true;

    HurtboxComponent hurt;
    hurt.boneName = StringID("chest");
    hurt.radius = 1.0f;

    // Attacker at (0, 0, 0), Defender at (1.5, 0, 0) -> distance 1.5 < radius sum 2.0 -> Hit!
    mgr.RegisterHitbox(100, hit, 0.0f, 0.0f, 0.0f);
    mgr.RegisterHurtbox(200, hurt, 1.5f, 0.0f, 0.0f);

    mgr.CheckCollisions();

    const auto& hits = mgr.GetRecentHits();
    DT_EXPECT_EQ(static_cast<u32>(hits.size()), static_cast<u32>(1));
    if (!hits.empty())
    {
        DT_EXPECT_EQ(hits[0].attackerId, static_cast<u64>(100));
        DT_EXPECT_EQ(hits[0].defenderId, static_cast<u64>(200));
        DT_EXPECT_NEAR(hits[0].damage, 25.0f, 0.001f);
    }
}

DT_TEST(HitboxManager_NoSelfDamage)
{
    HitboxManager mgr;

    HitboxComponent hit;
    hit.boneName = StringID("sword");
    hit.radius = 2.0f;
    hit.damage = 50.0f;
    hit.activeFrames = 2;
    hit.isActive = true;

    HurtboxComponent hurt;
    hurt.boneName = StringID("body");
    hurt.radius = 2.0f;

    // Same entityId 100
    mgr.RegisterHitbox(100, hit, 0.0f, 0.0f, 0.0f);
    mgr.RegisterHurtbox(100, hurt, 0.0f, 0.0f, 0.0f);

    mgr.CheckCollisions();

    const auto& hits = mgr.GetRecentHits();
    DT_EXPECT_EQ(static_cast<u32>(hits.size()), static_cast<u32>(0));
}

DT_TEST(HitboxManager_InactiveHitboxIgnored)
{
    HitboxManager mgr;

    HitboxComponent hit;
    hit.boneName = StringID("kick");
    hit.radius = 2.0f;
    hit.damage = 15.0f;
    hit.activeFrames = 0;
    hit.isActive = false;

    HurtboxComponent hurt;
    hurt.boneName = StringID("head");
    hurt.radius = 2.0f;

    mgr.RegisterHitbox(101, hit, 0.0f, 0.0f, 0.0f);
    mgr.RegisterHurtbox(202, hurt, 0.5f, 0.0f, 0.0f);

    mgr.CheckCollisions();

    const auto& hits = mgr.GetRecentHits();
    DT_EXPECT_EQ(static_cast<u32>(hits.size()), static_cast<u32>(0));
}
