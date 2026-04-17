#include "TestHarness.h"

#include <memory>
#include <vector>

#include "entities/Minion.h"
#include "systems/Lane.h"
#include "systems/WaveManager.h"

TEST(WaveManager, NoWaveBeforeFirstWaveTime)
{
    WaveManager wm;
    Lane lane;
    std::vector<std::unique_ptr<Minion>> minions;

    wm.update(10.0f, lane, minions);

    ASSERT_EQ(0, wm.getWaveCount());
    ASSERT_EQ(static_cast<std::size_t>(0), minions.size());
}

TEST(WaveManager, FirstWaveSpawnsAtFirstWaveTime)
{
    WaveManager wm;
    Lane lane;
    std::vector<std::unique_ptr<Minion>> minions;

    wm.update(50.0f, lane, minions);

    ASSERT_EQ(1, wm.getWaveCount());
    // 3 melee + 3 caster per team, 2 teams = 12 minions.
    ASSERT_EQ(static_cast<std::size_t>(12), minions.size());
}

TEST(WaveManager, SubsequentWavesOnInterval)
{
    WaveManager wm;
    Lane lane;
    std::vector<std::unique_ptr<Minion>> minions;

    // First at 45s, interval 25s -> second at 70s.
    wm.update(71.0f, lane, minions);

    ASSERT_EQ(2, wm.getWaveCount());
    ASSERT_EQ(static_cast<std::size_t>(24), minions.size());
}

TEST(WaveManager, CatchUpLoopHandlesLargeDeltas)
{
    // Large time jump: manager should spawn every wave it missed.
    WaveManager wm;
    Lane lane;
    std::vector<std::unique_ptr<Minion>> minions;

    wm.update(125.0f, lane, minions);

    ASSERT_EQ(4, wm.getWaveCount());
    ASSERT_EQ(static_cast<std::size_t>(48), minions.size());
}

TEST(WaveManager, ResetReturnsToInitialState)
{
    WaveManager wm;
    Lane lane;
    std::vector<std::unique_ptr<Minion>> minions;

    wm.update(100.0f, lane, minions);
    ASSERT_NE(0, wm.getWaveCount());

    wm.reset();
    ASSERT_EQ(0, wm.getWaveCount());
}

TEST(WaveManager, EachMinionTaggedWithCorrectWaveId)
{
    WaveManager wm;
    Lane lane;
    std::vector<std::unique_ptr<Minion>> minions;

    wm.update(50.0f, lane, minions);

    int firstWaveId = minions[0]->getWaveId();
    for (const auto& m : minions)
    {
        ASSERT_EQ(firstWaveId, m->getWaveId());
    }
    ASSERT_EQ(1, firstWaveId);
}

TEST(WaveManager, NewWaveHasDifferentWaveIdFromOld)
{
    WaveManager wm;
    Lane lane;
    std::vector<std::unique_ptr<Minion>> minions;

    wm.update(50.0f, lane, minions);
    const int wave1Count = static_cast<int>(minions.size());
    wm.update(75.0f, lane, minions);

    for (std::size_t i = wave1Count; i < minions.size(); ++i)
    {
        ASSERT_EQ(2, minions[i]->getWaveId());
    }
}
