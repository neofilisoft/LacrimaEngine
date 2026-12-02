#include "TestFramework.h"

#include "../../source/../../source/modules/lifesim/autonomy/AutonomySystem.h"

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
            def.convergence = 100.0f;      // "fully satisfied" state
            def.failureThreshold = 0.0f;   // "critical" state
            def.decayRatePerSecond = 1.0f;
            def.autonomyWeight = 1.0f;
        }
        return defs;
    }
}

DT_TEST(Autonomy_UrgencyIsZeroAtConvergence)
{
    auto defs = MakeDefaultDefinitions();
    const f32 urgency = ComputeUrgency(100.0f, defs[static_cast<usize>(NeedId::Hunger)]);
    DT_EXPECT_NEAR(urgency, 0.0f, 0.0001f);
}

DT_TEST(Autonomy_UrgencyIsMaxAtFailureThreshold)
{
    auto defs = MakeDefaultDefinitions();
    const f32 urgency = ComputeUrgency(0.0f, defs[static_cast<usize>(NeedId::Hunger)]);
    DT_EXPECT_NEAR(urgency, 1.0f, 0.0001f);
}

DT_TEST(Autonomy_UrgencyIsQuadraticNotLinear)
{
    auto defs = MakeDefaultDefinitions();
    const NeedDefinition& def = defs[static_cast<usize>(NeedId::Hunger)];

    // At 50% of the way from convergence to failure, urgency should be
    // 0.5^2 = 0.25, NOT 0.5 - this is the whole point of the quadratic
    // curve (see AutonomySystem.h rationale): near-failure needs must
    // dominate disproportionately, not just proportionally.
    const f32 urgencyAtHalfway = ComputeUrgency(50.0f, def);
    DT_EXPECT_NEAR(urgencyAtHalfway, 0.25f, 0.001f);

    // At 90% of the way to failure, urgency should be 0.9^2 = 0.81 -
    // dramatically higher than a linear curve's 0.9, confirming the
    // "single-minded pursuit near failure" property falls out naturally.
    const f32 urgencyNearFailure = ComputeUrgency(10.0f, def);
    DT_EXPECT_NEAR(urgencyNearFailure, 0.81f, 0.001f);
}

DT_TEST(Autonomy_SelectBestCandidatePicksHighestUrgencyNeed)
{
    auto defs = MakeDefaultDefinitions();

    NeedsComponent needs;
    needs.Set(NeedId::Hunger, 90.0f);  // Barely urgent.
    needs.Set(NeedId::Bladder, 5.0f);  // Extremely urgent.

    InteractionDef eatDef; eatDef.name = lacrima::StringID("Eat");
    InteractionDef toiletDef; toiletDef.name = lacrima::StringID("UseToilet");

    AutonomyCandidate eatCandidate;
    eatCandidate.def = &eatDef;
    eatCandidate.satisfies = { { NeedId::Hunger, 50.0f } };

    AutonomyCandidate toiletCandidate;
    toiletCandidate.def = &toiletDef;
    toiletCandidate.satisfies = { { NeedId::Bladder, 50.0f } };

    std::vector<AutonomyCandidate> candidates = { eatCandidate, toiletCandidate };

    const AutonomyCandidate* best = SelectBestCandidate(needs, defs, candidates);

    DT_EXPECT_TRUE(best != nullptr);
    if (best)
    {
        DT_EXPECT_EQ(best->def->name, lacrima::StringID("UseToilet"));
    }
}

DT_TEST(Autonomy_BasePriorityBreaksTiesBetweenEquallyUrgentNeeds)
{
    auto defs = MakeDefaultDefinitions();

    NeedsComponent needs;
    needs.Set(NeedId::Hunger, 50.0f);
    needs.Set(NeedId::Fun, 50.0f);

    InteractionDef lowPriority; lowPriority.name = lacrima::StringID("LowPri"); lowPriority.basePriority = 0.0f;
    InteractionDef highPriority; highPriority.name = lacrima::StringID("HighPri"); highPriority.basePriority = 100.0f;

    AutonomyCandidate a; a.def = &lowPriority; a.satisfies = { { NeedId::Hunger, 10.0f } };
    AutonomyCandidate b; b.def = &highPriority; b.satisfies = { { NeedId::Fun, 10.0f } };

    std::vector<AutonomyCandidate> candidates = { a, b };
    const AutonomyCandidate* best = SelectBestCandidate(needs, defs, candidates);

    DT_EXPECT_TRUE(best != nullptr);
    if (best)
    {
        DT_EXPECT_EQ(best->def->name, lacrima::StringID("HighPri"));
    }
}

DT_TEST(Autonomy_EmptyCandidateListReturnsNull)
{
    auto defs = MakeDefaultDefinitions();
    NeedsComponent needs;
    std::vector<AutonomyCandidate> empty;

    const AutonomyCandidate* best = SelectBestCandidate(needs, defs, empty);
    DT_EXPECT_TRUE(best == nullptr);
}

DT_TEST(Autonomy_MultiNeedCandidateSumsUrgency)
{
    auto defs = MakeDefaultDefinitions();

    NeedsComponent needs;
    needs.Set(NeedId::Hunger, 0.0f);   // Max urgency (1.0)
    needs.Set(NeedId::Bladder, 100.0f); // Zero urgency (0.0)
    needs.Set(NeedId::Social, 0.0f);    // Max urgency (1.0)

    InteractionDef multiDef; multiDef.name = lacrima::StringID("MultiSatisfy");
    InteractionDef singleDef; singleDef.name = lacrima::StringID("SingleSatisfy");

    // A candidate satisfying two maximally-urgent needs should outscore
    // one satisfying only a single maximally-urgent need, since scores
    // sum across satisfies[].
    AutonomyCandidate multi;
    multi.def = &multiDef;
    multi.satisfies = { { NeedId::Hunger, 10.0f }, { NeedId::Social, 10.0f } };

    AutonomyCandidate single;
    single.def = &singleDef;
    single.satisfies = { { NeedId::Hunger, 10.0f } };

    std::vector<AutonomyCandidate> candidates = { single, multi };
    const AutonomyCandidate* best = SelectBestCandidate(needs, defs, candidates);

    DT_EXPECT_TRUE(best != nullptr);
    if (best)
    {
        DT_EXPECT_EQ(best->def->name, lacrima::StringID("MultiSatisfy"));
    }
}



