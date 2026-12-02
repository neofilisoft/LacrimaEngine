#include "TestFramework.h"

#include "../../source/modules/lifesim/needs/NeedsComponent.h"

using namespace lacrima;
using namespace lacrima::sim;

namespace
{
    std::array<NeedDefinition, kNeedCount> MakeDefaultDefinitions()
    {
        std::array<NeedDefinition, kNeedCount> defs;
        for (auto& def : defs)
        {
            def.minValue = 0.0f;
            def.maxValue = 100.0f;
            def.convergence = 0.0f;       // Hunger-like: drifts DOWN toward 0 over time.
            def.decayRatePerSecond = 1.0f;
            def.failureThreshold = 0.0f;
            def.autonomyWeight = 1.0f;
        }
        return defs;
    }
}

DT_TEST(Needs_DecayMovesTowardConvergence)
{
    auto defs = MakeDefaultDefinitions();
    NeedsComponent needs;
    needs.Set(NeedId::Hunger, 100.0f);

    DecayNeeds(needs, defs, 1.0f); // 1 second at rate 1.0/sec.

    DT_EXPECT_NEAR(needs.Get(NeedId::Hunger), 99.0f, 0.0001f);
}

DT_TEST(Needs_DecayNeverOvershootsConvergence)
{
    auto defs = MakeDefaultDefinitions();
    defs[static_cast<usize>(NeedId::Hunger)].decayRatePerSecond = 1000.0f; // Absurdly fast decay.

    NeedsComponent needs;
    needs.Set(NeedId::Hunger, 5.0f);

    DecayNeeds(needs, defs, 1.0f);

    // Convergence is 0.0f; even with a huge decay rate, value should clamp
    // exactly at convergence, never go negative from overshoot.
    DT_EXPECT_NEAR(needs.Get(NeedId::Hunger), 0.0f, 0.0001f);
}

DT_TEST(Needs_RisingConvergenceWorksSameDirection)
{
    auto defs = MakeDefaultDefinitions();
    // A need whose convergence is ABOVE current value should rise, not fall -
    // proving DecayNeeds is genuinely direction-agnostic, not hardcoded
    // to always decrement.
    defs[static_cast<usize>(NeedId::Fun)].convergence = 100.0f;
    defs[static_cast<usize>(NeedId::Fun)].decayRatePerSecond = 2.0f;

    NeedsComponent needs;
    needs.Set(NeedId::Fun, 50.0f);

    DecayNeeds(needs, defs, 1.0f);

    DT_EXPECT_NEAR(needs.Get(NeedId::Fun), 52.0f, 0.0001f);
}

DT_TEST(Needs_ApplyDeltaClampsToRange)
{
    auto defs = MakeDefaultDefinitions();
    NeedsComponent needs;
    needs.Set(NeedId::Hunger, 90.0f);

    ApplyNeedDelta(needs, defs[static_cast<usize>(NeedId::Hunger)], NeedId::Hunger, 50.0f);

    DT_EXPECT_NEAR(needs.Get(NeedId::Hunger), 100.0f, 0.0001f); // Clamped at maxValue.
}

DT_TEST(Needs_ApplyNegativeDeltaClampsAtMin)
{
    auto defs = MakeDefaultDefinitions();
    NeedsComponent needs;
    needs.Set(NeedId::Bladder, 10.0f);

    ApplyNeedDelta(needs, defs[static_cast<usize>(NeedId::Bladder)], NeedId::Bladder, -50.0f);

    DT_EXPECT_NEAR(needs.Get(NeedId::Bladder), 0.0f, 0.0001f); // Clamped at minValue.
}

DT_TEST(Needs_AllNeedsDecayIndependently)
{
    auto defs = MakeDefaultDefinitions();
    defs[static_cast<usize>(NeedId::Hunger)].decayRatePerSecond = 1.0f;
    defs[static_cast<usize>(NeedId::Social)].decayRatePerSecond = 5.0f;

    NeedsComponent needs;
    needs.Set(NeedId::Hunger, 100.0f);
    needs.Set(NeedId::Social, 100.0f);

    DecayNeeds(needs, defs, 1.0f);

    DT_EXPECT_NEAR(needs.Get(NeedId::Hunger), 99.0f, 0.0001f);
    DT_EXPECT_NEAR(needs.Get(NeedId::Social), 95.0f, 0.0001f);
}



