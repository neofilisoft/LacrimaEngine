// Copyright Neofilisoft. All Rights Reserved.
#include "TestFramework.h"
#include "../../source/modules/lifesim/genetics/GeneticsSystem.h"

using namespace lacrima;
using namespace lacrima::sim;

DT_TEST(Genetics_InheritanceIsDeterministic)
{
    GeneticProfile p1;
    p1.activeTraits = static_cast<u32>(Trait::Charismatic) | static_cast<u32>(Trait::Neat);
    p1.skinTone = 0.8f;
    p1.eyeColor = 0.2f;

    GeneticProfile p2;
    p2.activeTraits = static_cast<u32>(Trait::Lazy) | static_cast<u32>(Trait::Genius);
    p2.skinTone = 0.2f;
    p2.eyeColor = 0.8f;

    // Same seed should produce identical children
    GeneticProfile childA = GeneticsSystem::Inherit(p1, p2, 12345);
    GeneticProfile childB = GeneticsSystem::Inherit(p1, p2, 12345);

    DT_EXPECT_EQ(childA.activeTraits, childB.activeTraits);
    DT_EXPECT_EQ(childA.skinTone, childB.skinTone);
    DT_EXPECT_EQ(childA.eyeColor, childB.eyeColor);
}

DT_TEST(Genetics_ChildGetsTraitsFromParents)
{
    GeneticProfile p1;
    p1.activeTraits = static_cast<u32>(Trait::Athletic);
    
    GeneticProfile p2;
    p2.activeTraits = static_cast<u32>(Trait::Athletic);
    
    // Very likely to inherit Athletic
    bool gotAthletic = false;
    for (int i = 0; i < 10; ++i)
    {
        GeneticProfile c = GeneticsSystem::Inherit(p1, p2, i);
        if (HasTrait(c.activeTraits, Trait::Athletic))
        {
            gotAthletic = true;
            break;
        }
    }
    
    DT_EXPECT_TRUE(gotAthletic);
}




