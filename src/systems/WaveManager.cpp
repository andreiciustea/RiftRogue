#include "systems/WaveManager.h"

#include <array>

namespace
{
    // Three vertical formation slots for melee frontline and caster backline.
    // Shared constant avoids the magic-number duplication across the two blocks.
    constexpr std::array<float, 3> kFormationYOffsets = { -22.0f, 0.0f, 22.0f };

    // Horizontal gap between melee frontline and caster backline at spawn.
    constexpr float kBackBaseSpacing = 44.0f;
}

WaveManager::WaveManager()
    : m_config(),
      m_nextWaveTime(m_config.firstWaveTime),
      m_waveCount(0)
{
}

void WaveManager::update(float matchTimeSeconds,
                         const Lane& lane,
                         std::vector<std::unique_ptr<Minion>>& outMinions)
{
    // A `while` loop handles the case where multiple waves should spawn
    // in one tick (e.g. after a long pause). Each loop spawns exactly one
    // wave and advances m_nextWaveTime by the interval.
    while (matchTimeSeconds >= m_nextWaveTime)
    {
        const int nextWaveNumber = m_waveCount + 1;

        spawnWaveForTeam(nextWaveNumber, Team::Blue, lane, outMinions);
        spawnWaveForTeam(nextWaveNumber, Team::Red,  lane, outMinions);

        ++m_waveCount;
        m_nextWaveTime += m_config.spawnInterval;
    }
}

void WaveManager::reset()
{
    m_nextWaveTime = m_config.firstWaveTime;
    m_waveCount = 0;
}

int WaveManager::getWaveCount() const
{
    return m_waveCount;
}

float WaveManager::getNextWaveTime() const
{
    return m_nextWaveTime;
}

const WaveConfig& WaveManager::getConfig() const
{
    return m_config;
}

bool WaveManager::waveHasSiegeMinion(int waveNumber) const
{
    // TODO: add siege minions on a cadence (e.g. every third wave).
    (void)waveNumber;
    return false;
}

void WaveManager::spawnWaveForTeam(int waveNumber,
                                   Team team,
                                   const Lane& lane,
                                   std::vector<std::unique_ptr<Minion>>& outMinions)
{
    // waveNumber is intentionally unused while siege scaling is disabled.
    // Keeping the parameter so scaling can be added without an API change.
    (void)waveNumber;

    const Vector2 spawnPoint = (team == Team::Blue)
        ? lane.getBlueMinionSpawn()
        : lane.getRedMinionSpawn();

    const Vector2 direction = lane.getDirectionForTeam(team);

    // Frontline: 3 melee at the spawn point.
    {
        const Stats meleeStats = createMinionStats(MinionRole::Melee);
        for (float yOffset : kFormationYOffsets)
        {
            const Vector2 position = spawnPoint + Vector2(0.0f, yOffset);
            auto minion = std::make_unique<Minion>(
                position, team, meleeStats, MinionRole::Melee, direction);
            minion->setFormationOffset(yOffset);
            minion->setWaveId(waveNumber);
            outMinions.push_back(std::move(minion));
        }
    }

    // Backline: 3 casters behind the frontline (in the direction opposite
    // to the team's advance).
    {
        const Stats casterStats = createMinionStats(MinionRole::Caster);
        const Vector2 backBase = spawnPoint - (direction * kBackBaseSpacing);
        for (float yOffset : kFormationYOffsets)
        {
            const Vector2 position = backBase + Vector2(0.0f, yOffset);
            auto minion = std::make_unique<Minion>(
                position, team, casterStats, MinionRole::Caster, direction);
            minion->setFormationOffset(yOffset);
            minion->setWaveId(waveNumber);
            outMinions.push_back(std::move(minion));
        }
    }
}

Stats WaveManager::createMinionStats(MinionRole role) const
{
    Stats stats;

    switch (role)
    {
    case MinionRole::Melee:
        stats.maxHealth     = 477.0f;
        stats.currentHealth = 477.0f;
        stats.attackDamage  = 12.0f;
        stats.attackRange   = 34.0f;
        stats.attackCooldown = 0.8f;
        stats.moveSpeed     = 39.0f;
        break;

    case MinionRole::Caster:
        stats.maxHealth     = 296.0f;
        stats.currentHealth = 296.0f;
        stats.attackDamage  = 24.0f;
        stats.attackRange   = 150.0f;
        stats.attackCooldown = 1.5f;
        stats.moveSpeed     = 39.0f;
        break;

    case MinionRole::Siege:
    default:
        // Siege stats are kept so the role can be re-enabled without
        // rewriting the stat table. Not currently spawned.
        stats.maxHealth     = 912.0f;
        stats.currentHealth = 912.0f;
        stats.attackDamage  = 41.0f;
        stats.attackRange   = 92.0f;
        stats.attackCooldown = 1.0f;
        stats.moveSpeed     = 39.0f;
        break;
    }

    return stats;
}
