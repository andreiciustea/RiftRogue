#include "systems/TargetingSystem.h"

#include <limits>

#include "systems/CollisionSystem.h"

Unit* TargetingSystem::findNearestEnemyInRange(Unit& seeker,
                                               const std::vector<Unit*>& candidates,
                                               float range)
{
    Unit* bestTarget = nullptr;
    // Compare squared distances; one sqrt saved per candidate.
    float bestDistanceSq = std::numeric_limits<float>::max();
    const float rangeSq = range * range;

    const Vector2 seekerCenter = seeker.getCenter();

    for (Unit* candidate : candidates)
    {
        if (!isValidEnemyTarget(seeker, candidate, range))
        {
            continue;
        }

        const float distanceSq = seekerCenter.distanceSquaredTo(candidate->getCenter());
        if (distanceSq <= rangeSq && distanceSq < bestDistanceSq)
        {
            bestDistanceSq = distanceSq;
            bestTarget = candidate;
        }
    }

    return bestTarget;
}

Unit* TargetingSystem::findNearestEnemyInRangeByTeams(Team seekerTeam,
                                                      const Vector2& seekerCenter,
                                                      float range,
                                                      const std::vector<Unit*>& candidates)
{
    Unit* bestTarget = nullptr;
    float bestDistanceSq = std::numeric_limits<float>::max();
    const float rangeSq = range * range;

    for (Unit* candidate : candidates)
    {
        if (candidate == nullptr)                  continue;
        if (!candidate->isAlive())                 continue;
        if (candidate->getTeam() == seekerTeam)    continue;
        if (candidate->getTeam() == Team::Neutral) continue;

        const float distanceSq = seekerCenter.distanceSquaredTo(candidate->getCenter());
        if (distanceSq <= rangeSq && distanceSq < bestDistanceSq)
        {
            bestDistanceSq = distanceSq;
            bestTarget = candidate;
        }
    }

    return bestTarget;
}

std::vector<Unit*> TargetingSystem::collectValidEnemyTargets(Unit& seeker,
                                                             const std::vector<Unit*>& candidates,
                                                             float range)
{
    std::vector<Unit*> results;
    results.reserve(candidates.size());

    for (Unit* candidate : candidates)
    {
        if (isValidEnemyTarget(seeker, candidate, range))
        {
            results.push_back(candidate);
        }
    }

    return results;
}

bool TargetingSystem::isValidEnemyTarget(const Unit& seeker, const Unit* candidate, float range)
{
    if (candidate == nullptr)                     return false;
    if (&seeker == candidate)                     return false;
    if (!seeker.isAlive() || !candidate->isAlive()) return false;
    if (candidate->getTeam() == seeker.getTeam()) return false;
    if (candidate->getTeam() == Team::Neutral)    return false;

    return CollisionSystem::isWithinRange(seeker, *candidate, range);
}
