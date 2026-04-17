#ifndef RIFTROGUE_COMBATSYSTEM_H
#define RIFTROGUE_COMBATSYSTEM_H

#include <unordered_map>
#include <vector>

#include "entities/Unit.h"

// Resolves auto-attacks for a collection of Unit pointers.
//
// Currently not wired in Game.cpp handles combat inline. Kept as a
// home for future refactoring if combat handling grows larger.
class CombatSystem
{
public:
    CombatSystem();

    void update(float deltaTime, const std::vector<Unit*>& allUnits);

    Unit* getCurrentTarget(const Unit* attacker) const;
    void clearTarget(const Unit* attacker);
    void clearAllTargets();

private:
    void updateAttacker(Unit* attacker, const std::vector<Unit*>& allUnits);
    Unit* acquireTarget(Unit& attacker, const std::vector<Unit*>& allUnits);
    bool shouldKeepCurrentTarget(Unit& attacker, Unit* target) const;
    void performAutoAttack(Unit& attacker, Unit& target);

private:
    std::unordered_map<const Unit*, Unit*> m_currentTargets;
};

#endif
