#ifndef RIFTROGUE_TARGETINGSYSTEM_H
#define RIFTROGUE_TARGETINGSYSTEM_H

#include <vector>

#include "entities/Unit.h"

class TargetingSystem
{
public:
    static Unit* findNearestEnemyInRange(Unit& seeker,
                                         const std::vector<Unit*>& candidates,
                                         float range);

    static Unit* findNearestEnemyInRangeByTeams(Team seekerTeam,
                                                const Vector2& seekerCenter,
                                                float range,
                                                const std::vector<Unit*>& candidates);

    static std::vector<Unit*> collectValidEnemyTargets(Unit& seeker,
                                                       const std::vector<Unit*>& candidates,
                                                       float range);

private:
    static bool isValidEnemyTarget(const Unit& seeker, const Unit* candidate, float range);
};

#endif
