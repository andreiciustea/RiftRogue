#include "TestHarness.h"

#include "entities/Unit.h"
#include "systems/TargetingSystem.h"

namespace
{
    Unit makeUnitAt(Vector2 pos, Team team, float range = 100.0f)
    {
        Stats s;
        s.maxHealth = 100.0f;
        s.currentHealth = 100.0f;
        s.attackRange = range;
        return Unit(pos, 20, 20, team, UnitType::Unknown, s);
    }
}

TEST(Targeting, PicksNearestEnemyInRange)
{
    Unit seeker = makeUnitAt(Vector2(0, 0), Team::Blue);
    Unit near   = makeUnitAt(Vector2(30, 0), Team::Red);
    Unit far    = makeUnitAt(Vector2(80, 0), Team::Red);

    std::vector<Unit*> candidates = { &near, &far };
    Unit* picked = TargetingSystem::findNearestEnemyInRange(seeker, candidates, 200.0f);

    ASSERT_EQ(&near, picked);
}

TEST(Targeting, SkipsSameTeam)
{
    Unit seeker = makeUnitAt(Vector2(0, 0), Team::Blue);
    Unit ally   = makeUnitAt(Vector2(10, 0), Team::Blue);
    Unit enemy  = makeUnitAt(Vector2(60, 0), Team::Red);

    std::vector<Unit*> candidates = { &ally, &enemy };
    Unit* picked = TargetingSystem::findNearestEnemyInRange(seeker, candidates, 200.0f);

    ASSERT_EQ(&enemy, picked);
}

TEST(Targeting, SkipsNeutral)
{
    Unit seeker  = makeUnitAt(Vector2(0, 0), Team::Blue);
    Unit neutral = makeUnitAt(Vector2(10, 0), Team::Neutral);
    Unit enemy   = makeUnitAt(Vector2(60, 0), Team::Red);

    std::vector<Unit*> candidates = { &neutral, &enemy };
    Unit* picked = TargetingSystem::findNearestEnemyInRange(seeker, candidates, 200.0f);

    ASSERT_EQ(&enemy, picked);
}

TEST(Targeting, SkipsDead)
{
    Unit seeker = makeUnitAt(Vector2(0, 0), Team::Blue);
    Unit dead   = makeUnitAt(Vector2(10, 0), Team::Red);
    Unit alive  = makeUnitAt(Vector2(60, 0), Team::Red);

    dead.takeDamage(9999.0f);

    std::vector<Unit*> candidates = { &dead, &alive };
    Unit* picked = TargetingSystem::findNearestEnemyInRange(seeker, candidates, 200.0f);

    ASSERT_EQ(&alive, picked);
}

TEST(Targeting, ReturnsNullWhenNoneInRange)
{
    Unit seeker = makeUnitAt(Vector2(0, 0), Team::Blue);
    Unit enemy  = makeUnitAt(Vector2(500, 0), Team::Red);

    std::vector<Unit*> candidates = { &enemy };
    Unit* picked = TargetingSystem::findNearestEnemyInRange(seeker, candidates, 200.0f);

    ASSERT_EQ(nullptr, picked);
}

TEST(Targeting, SkipsSelfPointer)
{
    Unit seeker = makeUnitAt(Vector2(0, 0), Team::Blue);
    Unit enemy  = makeUnitAt(Vector2(40, 0), Team::Red);

    std::vector<Unit*> candidates = { &seeker, &enemy };
    Unit* picked = TargetingSystem::findNearestEnemyInRange(seeker, candidates, 200.0f);

    ASSERT_EQ(&enemy, picked);
}

TEST(Targeting, NullptrInCandidateListIsSafe)
{
    Unit seeker = makeUnitAt(Vector2(0, 0), Team::Blue);
    Unit enemy  = makeUnitAt(Vector2(40, 0), Team::Red);

    std::vector<Unit*> candidates = { nullptr, &enemy };
    Unit* picked = TargetingSystem::findNearestEnemyInRange(seeker, candidates, 200.0f);

    ASSERT_EQ(&enemy, picked);
}

TEST(Targeting, CollectValidEnemyTargetsReturnsOnlyEnemies)
{
    Unit seeker = makeUnitAt(Vector2(0, 0), Team::Blue);
    Unit ally   = makeUnitAt(Vector2(10, 0), Team::Blue);
    Unit e1     = makeUnitAt(Vector2(20, 0), Team::Red);
    Unit e2     = makeUnitAt(Vector2(30, 0), Team::Red);

    std::vector<Unit*> candidates = { &ally, &e1, &e2 };
    auto enemies = TargetingSystem::collectValidEnemyTargets(seeker, candidates, 500.0f);

    ASSERT_EQ(static_cast<std::size_t>(2), enemies.size());
}
