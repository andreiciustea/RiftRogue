#include "systems/CombatSystem.h"

#include "systems/CollisionSystem.h"
#include "systems/TargetingSystem.h"

CombatSystem::CombatSystem()
    : m_currentTargets()
{
}

void CombatSystem::update(float deltaTime, const std::vector<Unit*>& allUnits)
{
    (void)deltaTime;

    for (Unit* attacker : allUnits)
    {
        if (attacker == nullptr)
        {
            continue;
        }

        updateAttacker(attacker, allUnits);
    }
}

Unit* CombatSystem::getCurrentTarget(const Unit* attacker) const
{
    if (attacker == nullptr)
    {
        return nullptr;
    }

    auto it = m_currentTargets.find(attacker);
    return (it != m_currentTargets.end()) ? it->second : nullptr;
}

void CombatSystem::clearTarget(const Unit* attacker)
{
    if (attacker == nullptr)
    {
        return;
    }

    m_currentTargets.erase(attacker);
}

void CombatSystem::clearAllTargets()
{
    m_currentTargets.clear();
}

void CombatSystem::updateAttacker(Unit* attacker, const std::vector<Unit*>& allUnits)
{
    if (attacker == nullptr || !attacker->isAlive())
    {
        clearTarget(attacker);
        return;
    }

    Unit* target = getCurrentTarget(attacker);

    if (!shouldKeepCurrentTarget(*attacker, target))
    {
        target = acquireTarget(*attacker, allUnits);

        if (target != nullptr)
        {
            m_currentTargets[attacker] = target;
        }
        else
        {
            clearTarget(attacker);
            return;
        }
    }

    if (attacker->canAttack() && target != nullptr)
    {
        performAutoAttack(*attacker, *target);

        if (!target->isAlive())
        {
            clearTarget(attacker);
        }
    }
}

Unit* CombatSystem::acquireTarget(Unit& attacker, const std::vector<Unit*>& allUnits)
{
    return TargetingSystem::findNearestEnemyInRange(
        attacker,
        allUnits,
        attacker.getStats().attackRange
    );
}

bool CombatSystem::shouldKeepCurrentTarget(Unit& attacker, Unit* target) const
{
    if (target == nullptr)                         return false;
    if (!attacker.isAlive() || !target->isAlive()) return false;
    if (target->getTeam() == attacker.getTeam())   return false;

    return CollisionSystem::isWithinRange(attacker, *target, attacker.getStats().attackRange);
}

void CombatSystem::performAutoAttack(Unit& attacker, Unit& target)
{
    // Melee / hitscan path ranged attacks should spawn a projectile
    // elsewhere instead of calling this.
    target.takeDamage(attacker.getStats().attackDamage);
    attacker.resetAttackTimer();
}
