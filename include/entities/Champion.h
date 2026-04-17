#ifndef RIFTROGUE_CHAMPION_H
#define RIFTROGUE_CHAMPION_H

#include "entities/Unit.h"
#include "utils/Vector2.h"

class Champion : public Unit
{
public:
    Champion();
    Champion(const Vector2& position,
             Team team,
             const Stats& stats,
             bool isPlayerControlled);

    virtual ~Champion() = default;

    virtual void update(float deltaTime) override;
    virtual void render(SDL_Renderer* renderer) const override;

    void setMoveDirection(const Vector2& direction);
    void stopMovement();

    bool isPlayerControlled() const;

    void setSpawnPosition(const Vector2& spawnPosition);
    Vector2 getSpawnPosition() const;

    // Optional world bounds used to clamp champion position. If w/h are
    // zero (default) no clamping is applied.
    void setWorldBounds(float width, float height);

    // Optional lane rect. When set, the champion is also clamped to stay
    // inside it. Takes precedence over world bounds inside the rect.
    void setLaneBounds(float x, float y, float width, float height);

    // Same single-target tracking model as Minion. Game reuses
    // choosePreferredTarget() for both.
    void setCurrentTarget(Unit* target);
    Unit* getCurrentTarget() const;
    void clearCurrentTarget();
    bool canKeepTarget(Unit* target) const;

    // If true, auto-attacks spawn a projectile instead of applying
    // melee damage directly.
    void setUsesProjectileAttack(bool usesProjectile);
    bool usesProjectileAttack() const;

    // Abilities. tryCastX returns true on success (mana spent, cooldown
    // started). Game is responsible for spawning Q's projectile.
    bool canCastQ() const;
    bool canCastE() const;
    bool tryCastQ();
    bool tryCastE();

    float getCooldownQ() const;
    float getCooldownE() const;

    bool isBattleSurgeActive() const;
    float getBattleSurgeTimeRemaining() const;

    void addGold(int amount);
    bool spendGold(int amount);
    int getGold() const;

    void startRespawn(float durationSeconds);
    void respawnNow();

    bool isRespawning() const;
    float getRespawnTimeRemaining() const;

private:
    void updateMovement(float deltaTime);
    void updateRespawn(float deltaTime);
    void updateAbilityCooldowns(float deltaTime);
    void updateManaRegen(float deltaTime);
    void updateBattleSurge(float deltaTime);
    void updateHealthRegen(float deltaTime);
    void startBattleSurge();
    void endBattleSurge();
    void clampToWorldBounds();

protected:
    // Overridden so a dead champion starts a respawn timer instead of
    // staying inactive like Unit::handleDeath() leaves it.
    virtual void handleDeath() override;

private:
    bool m_isPlayerControlled;
    Vector2 m_moveDirection;
    Vector2 m_spawnPosition;

    float m_worldWidth;
    float m_worldHeight;

    // Lane clamp rect. When m_laneWidth/Height > 0, the champion stays
    // inside the rect defined by (m_laneX, m_laneY, m_laneWidth, m_laneHeight).
    float m_laneX;
    float m_laneY;
    float m_laneWidth;
    float m_laneHeight;

    int m_gold;

    Unit* m_currentTarget;
    bool m_usesProjectileAttack;

    bool m_isRespawning;
    float m_respawnDuration;
    float m_respawnTimeRemaining;

    // Ability cooldowns, ticking toward 0. 0 = ready.
    float m_cooldownQ;
    float m_cooldownE;

    // Battle Surge timer. Bonuses are added when the surge starts and
    // subtracted when it ends, so net change over a cast is zero.
    bool m_isBattleSurgeActive;
    float m_battleSurgeTimer;

    // Health regen state. m_lastHealth tracks the previous frame's HP
    // so we can tell when damage was taken this frame. m_timeSinceDamage
    // counts up; regen kicks in once it passes the idle threshold.
    float m_lastHealth;
    float m_timeSinceDamage;
};

#endif
