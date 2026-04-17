#ifndef RIFTROGUE_CHAMPIONAICONTROLLER_H
#define RIFTROGUE_CHAMPIONAICONTROLLER_H

#include <vector>

#include "entities/Champion.h"
#include "entities/Unit.h"
#include "systems/Lane.h"

// Rule-based lane AI for the enemy champion. Each frame it picks the
// highest-priority rule that applies and writes a move direction and
// target onto the champion. Movement itself happens in the champion's
// own update keeping decisions separate from motion makes this
// easier to test.
//
// The only cross-frame state is a retreat latch with hysteresis so HP
// at the threshold doesn't cause oscillation.
class ChampionAIController
{
public:
    enum class Mode
    {
        Retreat,
        AttackPlayer,
        AttackMinion,
        HoldPosition,
        Advance
    };

    ChampionAIController();

    void update(float deltaTime,
                Champion& controlledChampion,
                Champion* playerChampion,
                const std::vector<Unit*>& activeUnits,
                const Lane& lane);

    void reset();

    Mode getLastMode() const;

    // Ability intent output. Game reads this after update() to spawn
    // the Q projectile on the AI's behalf
    // the projectile list, so it can't spawn directly. take... clears
    // the flag on read.
    bool takeWantsToCastQ();
    Unit* getIntendedQTarget() const;

private:
    // Rule evaluators. Each returns true if the rule fired, in which
    // case it has already set the champion's move direction and target.
    bool evaluateRetreat(Champion& self, const Lane& lane);
    bool evaluateAttackPlayer(Champion& self,
                              Champion* player,
                              const std::vector<Unit*>& activeUnits);
    bool evaluateAttackMinion(Champion& self,
                              const std::vector<Unit*>& activeUnits);
    bool evaluateHoldPosition(Champion& self,
                              const std::vector<Unit*>& activeUnits,
                              const Lane& lane);
    void evaluateAdvance(Champion& self, const Lane& lane);

    Unit* findNearestEnemyInRange(const Champion& self,
                                  const std::vector<Unit*>& activeUnits,
                                  float range) const;
    Unit* findNearestAllyMinion(const Champion& self,
                                const std::vector<Unit*>& activeUnits) const;
    float distanceToNearestAllyMinion(const Champion& self,
                                      const std::vector<Unit*>& activeUnits) const;

private:
    bool m_isRetreating;
    float m_holdTimer;
    Mode m_lastMode;

    bool m_wantsToCastQ;
    Unit* m_intendedQTarget;
};

#endif
