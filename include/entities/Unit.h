#ifndef RIFTROGUE_UNIT_H
#define RIFTROGUE_UNIT_H

#include "data/Stats.h"
#include "entities/Entity.h"

class Unit : public Entity
{
public:
    Unit();
    Unit(const Vector2& position,
         float width,
         float height,
         Team team,
         UnitType unitType,
         const Stats& stats);

    virtual ~Unit() = default;

    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) const override;

    // Apply damage. If `attacker` is non-null it is recorded as the
    // last damager, used for gold attribution on kill. The single-arg
    // overload stays for damage sources that don't have a unit origin.
    void takeDamage(float rawDamage);
    void takeDamage(float rawDamage, Unit* attacker);
    void heal(float amount);

    bool isAlive() const;
    bool canAttack() const;
    void resetAttackTimer();
    void reduceAttackCooldown(float deltaTime);

    Stats& getStats();
    const Stats& getStats() const;
    void setStats(const Stats& stats);

    // Returns the unit that last applied damage, or nullptr if nothing
    // has been recorded. Clear this on respawn to avoid stale pointers.
    Unit* getLastDamager() const;
    void clearLastDamager();

protected:
    float calculateDamageTaken(float rawDamage) const;
    virtual void handleDeath();

protected:
    Stats m_stats;
    float m_attackTimer;
    Unit* m_lastDamager; // non-owning
};

#endif
