#ifndef RIFTROGUE_WAVEMANAGER_H
#define RIFTROGUE_WAVEMANAGER_H

#include <memory>
#include <vector>

#include "entities/Minion.h"
#include "systems/Lane.h"

struct WaveConfig
{
    float firstWaveTime = 45.0f;
    float spawnInterval = 25.0f;
};

class WaveManager
{
public:
    WaveManager();

    void update(float matchTimeSeconds,
                const Lane& lane,
                std::vector<std::unique_ptr<Minion>>& outMinions);

    void reset();

    int getWaveCount() const;
    float getNextWaveTime() const;
    const WaveConfig& getConfig() const;

private:
    void spawnWaveForTeam(int waveNumber,
                          Team team,
                          const Lane& lane,
                          std::vector<std::unique_ptr<Minion>>& outMinions);

    Stats createMinionStats(MinionRole role) const;
    bool waveHasSiegeMinion(int waveNumber) const;

private:
    WaveConfig m_config;
    float m_nextWaveTime;
    int m_waveCount;
};

#endif
