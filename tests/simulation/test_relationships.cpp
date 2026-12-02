// Copyright Neofilisoft. All Rights Reserved.
#include "TestFramework.h"
#include "../../source/modules/lifesim/relationships/RelationshipGraph.h"

using namespace lacrima;
using namespace lacrima::sim;

DT_TEST(Relationships_InitialScoreIsZero)
{
    RelationshipGraph graph;
    Entity e1{1, 1};
    Entity e2{2, 1};
    
    RelationshipScore s = graph.GetScore(e1, e2, 0);
    DT_EXPECT_EQ(s.friendship, 0.0f);
    DT_EXPECT_EQ(s.romance, 0.0f);
    DT_EXPECT_EQ(s.rivalry, 0.0f);
}

DT_TEST(Relationships_AddInteractionAppliesDelta)
{
    RelationshipGraph graph;
    Entity e1{1, 1};
    Entity e2{2, 1};

    graph.AddInteraction(e1, e2, 20.0f, 5.0f, 0.0f, 100);
    RelationshipScore s = graph.GetScore(e1, e2, 100);

    DT_EXPECT_EQ(s.friendship, 20.0f);
    DT_EXPECT_EQ(s.romance, 5.0f);
    DT_EXPECT_EQ(s.lastInteractionTick, static_cast<u64>(100));
}

DT_TEST(Relationships_ClampsToLimits)
{
    RelationshipGraph graph;
    Entity e1{1, 1};
    Entity e2{2, 1};

    graph.AddInteraction(e1, e2, 200.0f, -200.0f, 500.0f, 100);
    RelationshipScore s = graph.GetScore(e1, e2, 100);

    DT_EXPECT_EQ(s.friendship, 100.0f); // Max 100
    DT_EXPECT_EQ(s.romance, -100.0f);   // Min -100
    DT_EXPECT_EQ(s.rivalry, 100.0f);    // Max 100
}

DT_TEST(Relationships_LazyDecayWorks)
{
    RelationshipGraph graph;
    Entity e1{1, 1};
    Entity e2{2, 1};

    graph.AddInteraction(e1, e2, 50.0f, 0.0f, 0.0f, 0); // At tick 0
    
    // Check at tick 10000 (decay = 10000 * 0.0005 = 5.0)
    RelationshipScore s = graph.GetScore(e1, e2, 10000);
    
    DT_EXPECT_EQ(s.friendship, 45.0f); // 50 - 5
}

DT_TEST(Relationships_RemoveEntityCleansUp)
{
    RelationshipGraph graph;
    Entity e1{1, 1};
    Entity e2{2, 1};
    Entity e3{3, 1};

    graph.AddInteraction(e1, e2, 10.0f, 0.0f, 0.0f, 0);
    graph.AddInteraction(e2, e1, 10.0f, 0.0f, 0.0f, 0);
    graph.AddInteraction(e1, e3, 10.0f, 0.0f, 0.0f, 0);

    graph.RemoveEntity(e2);

    // e1 -> e2 and e2 -> e1 should be gone
    RelationshipScore s12 = graph.GetScore(e1, e2, 0);
    DT_EXPECT_EQ(s12.friendship, 0.0f);

    RelationshipScore s21 = graph.GetScore(e2, e1, 0);
    DT_EXPECT_EQ(s21.friendship, 0.0f);

    // e1 -> e3 should remain
    RelationshipScore s13 = graph.GetScore(e1, e3, 0);
    DT_EXPECT_EQ(s13.friendship, 10.0f);
}



