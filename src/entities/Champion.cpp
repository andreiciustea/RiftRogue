#include "entities/Champion.h"

#include <algorithm>

#include "data/GameConstants.h"

Champion::Champion()
    : Unit(),
      m_isPlayerControlled(false),
      m_moveDirection(0.0f, 0.0f),
      m_spawnPosition(0.0f, 0.0f),
      m_worldWidth(0.0f),
      m_worldHeight(0.0f),
      m_laneX(0.0f),
      m_laneY(0.0f),
      m_laneWidth(0.0f),
      m_laneHeight(0.0f),
      m_gold(0),
      m_currentTarget(nullptr),
      m_usesProjectileAttack(false),
      m_isRespawning(false),
      m_respawnDuration(5.0f),
      m_respawnTimeRemaining(0.0f),
      m_cooldownQ(0.0f),
      m_cooldownE(0.0f),
      m_isBattleSurgeActive(false),
      m_battleSurgeTimer(0.0f),
      m_lastHealth(0.0f),
      m_timeSinceDamage(GameConstants::kOutOfCombatDelay)
{
    m_unitType = UnitType::Champion;
    m_width = GameConstants::kChampionSize;
    m_height = GameConstants::kChampionSize;
}

Champion::Champion(const Vector2& position,
                   Team team,
                   const Stats& stats,
                   bool isPlayerControlled)
    : Unit(position,
           GameConstants::kChampionSize,
           GameConstants::kChampionSize,
           team,
           UnitType::Champion,
           stats),
      m_isPlayerControlled(isPlayerControlled),
      m_moveDirection(0.0f, 0.0f),
      m_spawnPosition(position),
      m_worldWidth(0.0f),
      m_worldHeight(0.0f),
      m_laneX(0.0f),
      m_laneY(0.0f),
      m_laneWidth(0.0f),
      m_laneHeight(0.0f),
      m_gold(0),
      m_currentTarget(nullptr),
      m_usesProjectileAttack(false),
      m_isRespawning(false),
      m_respawnDuration(5.0f),
      m_respawnTimeRemaining(0.0f),
      m_cooldownQ(0.0f),
      m_cooldownE(0.0f),
      m_isBattleSurgeActive(false),
      m_battleSurgeTimer(0.0f),
      m_lastHealth(stats.currentHealth),
      m_timeSinceDamage(GameConstants::kOutOfCombatDelay)
{
}

void Champion::update(float deltaTime)
{
    Unit::update(deltaTime);

    if (m_isRespawning)
    {
        updateRespawn(deltaTime);
        return;
    }

    if (!isAlive())
    {
        return;
    }

    // Tick cooldowns, mana regen, and the surge timer each frame.
    updateAbilityCooldowns(deltaTime);
    updateManaRegen(deltaTime);
    updateHealthRegen(deltaTime);
    updateBattleSurge(deltaTime);

    updateMovement(deltaTime);
    clampToWorldBounds();
}

void Champion::render(SDL_Renderer* renderer) const
{
    if (renderer == nullptr)
    {
        return;
    }

    if (m_active)
    {
        // Alive: normal render path.
        Unit::render(renderer);

        // Mana bar below the unit.
        const float barWidth = m_width;
        const float barHeight = 5.0f;
        const float barX = m_position.x;
        const float barY = m_position.y + m_height + 4.0f;

        SDL_FRect manaBackground{ barX, barY, barWidth, barHeight };
        SDL_SetRenderDrawColor(renderer, 40, 40, 60, 255);
        SDL_RenderFillRectF(renderer, &manaBackground);

        float manaPercent = 0.0f;
        if (m_stats.maxMana > 0.0f)
        {
            manaPercent = m_stats.currentMana / m_stats.maxMana;
        }
        manaPercent = std::clamp(manaPercent, 0.0f, 1.0f);

        SDL_FRect manaBar{ barX, barY, barWidth * manaPercent, barHeight };
        SDL_SetRenderDrawColor(renderer, 70, 150, 255, 255);
        SDL_RenderFillRectF(renderer, &manaBar);

        // White outline to distinguish the champion from minions.
        SDL_FRect bounds = getBounds();
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderDrawRectF(renderer, &bounds);
    }
    else if (m_isRespawning)
    {
        // Dead but respawning: ghost outline at the spawn point, with
        // a countdown bar showing progress toward respawn.
        SDL_FRect ghost{
            m_spawnPosition.x,
            m_spawnPosition.y,
            m_width,
            m_height
        };

        Uint8 r = 120, g = 120, b = 120;
        if (m_team == Team::Blue) { r = 60;  g = 100; b = 180; }
        else if (m_team == Team::Red) { r = 180; g = 70;  b = 70;  }

        // Faded body (no alpha blending enabled by default; use dim color).
        SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        SDL_RenderDrawRectF(renderer, &ghost);

        // Respawn progress bar above the ghost.
        const float barWidth = m_width;
        const float barHeight = 5.0f;
        const float barX = m_spawnPosition.x;
        const float barY = m_spawnPosition.y - 10.0f;

        SDL_FRect barBg{ barX, barY, barWidth, barHeight };
        SDL_SetRenderDrawColor(renderer, 40, 40, 40, 255);
        SDL_RenderFillRectF(renderer, &barBg);

        float progress = 0.0f;
        if (m_respawnDuration > 0.0f)
        {
            progress = 1.0f - (m_respawnTimeRemaining / m_respawnDuration);
        }
        progress = std::clamp(progress, 0.0f, 1.0f);

        SDL_FRect barFill{ barX, barY, barWidth * progress, barHeight };
        SDL_SetRenderDrawColor(renderer, 220, 200, 60, 255);
        SDL_RenderFillRectF(renderer, &barFill);
    }
}

void Champion::setMoveDirection(const Vector2& direction)
{
    m_moveDirection = direction.normalized();
}

void Champion::stopMovement()
{
    m_moveDirection = Vector2(0.0f, 0.0f);
}

bool Champion::isPlayerControlled() const
{
    return m_isPlayerControlled;
}

void Champion::setSpawnPosition(const Vector2& spawnPosition)
{
    m_spawnPosition = spawnPosition;
}

Vector2 Champion::getSpawnPosition() const
{
    return m_spawnPosition;
}

void Champion::setWorldBounds(float width, float height)
{
    m_worldWidth = width;
    m_worldHeight = height;
}

void Champion::setLaneBounds(float x, float y, float width, float height)
{
    m_laneX = x;
    m_laneY = y;
    m_laneWidth = width;
    m_laneHeight = height;
}

void Champion::setCurrentTarget(Unit* target)
{
    m_currentTarget = target;
}

Unit* Champion::getCurrentTarget() const
{
    return m_currentTarget;
}

void Champion::clearCurrentTarget()
{
    m_currentTarget = nullptr;
}

bool Champion::canKeepTarget(Unit* target) const
{
    // Same rule as Minion::canKeepTarget.
    if (target == nullptr)                      return false;
    if (!isAlive() || !target->isAlive())       return false;
    if (target->getTeam() == getTeam())         return false;

    const float keepRange = m_stats.attackRange + 28.0f;
    return getCenter().distanceTo(target->getCenter()) <= keepRange;
}

void Champion::setUsesProjectileAttack(bool usesProjectile)
{
    m_usesProjectileAttack = usesProjectile;
}

bool Champion::usesProjectileAttack() const
{
    return m_usesProjectileAttack;
}

void Champion::addGold(int amount)
{
    if (amount > 0)
    {
        m_gold += amount;
    }
}

bool Champion::spendGold(int amount)
{
    if (amount <= 0 || m_gold < amount)
    {
        return false;
    }

    m_gold -= amount;
    return true;
}

int Champion::getGold() const
{
    return m_gold;
}

void Champion::startRespawn(float durationSeconds)
{
    if (m_isRespawning)
    {
        return;
    }

    m_isRespawning = true;
    m_respawnDuration = durationSeconds;
    m_respawnTimeRemaining = durationSeconds;
    m_active = false;
    m_stats.currentHealth = 0.0f;
}

void Champion::respawnNow()
{
    m_isRespawning = false;
    m_respawnTimeRemaining = 0.0f;
    m_active = true;
    m_position = m_spawnPosition;
    m_stats.currentHealth = m_stats.maxHealth;
    m_stats.currentMana = m_stats.maxMana;
    m_currentTarget = nullptr;
    clearLastDamager();

    // End any in-progress surge so stats aren't left buffed. Clear
    // cooldowns so the player can cast immediately on respawn.
    if (m_isBattleSurgeActive)
    {
        endBattleSurge();
    }
    m_cooldownQ = 0.0f;
    m_cooldownE = 0.0f;

    m_lastHealth = m_stats.currentHealth;
    m_timeSinceDamage = GameConstants::kOutOfCombatDelay;

    stopMovement();
}

bool Champion::isRespawning() const
{
    return m_isRespawning;
}

float Champion::getRespawnTimeRemaining() const
{
    return m_respawnTimeRemaining;
}

void Champion::updateMovement(float deltaTime)
{
    const Vector2 velocity = m_moveDirection * m_stats.moveSpeed;
    m_position += velocity * deltaTime;
}

void Champion::updateRespawn(float deltaTime)
{
    if (!m_isRespawning)
    {
        return;
    }

    m_respawnTimeRemaining -= deltaTime;

    if (m_respawnTimeRemaining <= 0.0f)
    {
        respawnNow();
    }
}

void Champion::clampToWorldBounds()
{
    if (m_worldWidth > 0.0f && m_worldHeight > 0.0f)
    {
        m_position.x = std::clamp(m_position.x, 0.0f, m_worldWidth - m_width);
        m_position.y = std::clamp(m_position.y, 0.0f, m_worldHeight - m_height);
    }

    if (m_laneWidth > 0.0f && m_laneHeight > 0.0f)
    {
        const float minX = m_laneX;
        const float minY = m_laneY;
        const float maxX = m_laneX + m_laneWidth  - m_width;
        const float maxY = m_laneY + m_laneHeight - m_height;
        m_position.x = std::clamp(m_position.x, minX, maxX);
        m_position.y = std::clamp(m_position.y, minY, maxY);
    }
}

void Champion::handleDeath()
{
    // Start a respawn timer. startRespawn() handles m_active itself.
    m_currentTarget = nullptr;
    stopMovement();
    startRespawn(m_respawnDuration);
}



bool Champion::canCastQ() const
{
    return isAlive()
        && m_cooldownQ <= 0.0f
        && m_stats.currentMana >= GameConstants::kAbilityQManaCost;
}

bool Champion::canCastE() const
{
    return isAlive()
        && m_cooldownE <= 0.0f
        && m_stats.currentMana >= GameConstants::kAbilityEManaCost;
}

bool Champion::tryCastQ()
{
    if (!canCastQ()) return false;

    m_stats.currentMana -= GameConstants::kAbilityQManaCost;
    m_cooldownQ = GameConstants::kAbilityQCooldown;
    // Projectile spawn is Game's job (it owns the projectile list).
    return true;
}

bool Champion::tryCastE()
{
    if (!canCastE()) return false;

    m_stats.currentMana -= GameConstants::kAbilityEManaCost;
    m_cooldownE = GameConstants::kAbilityECooldown;
    startBattleSurge();
    return true;
}

float Champion::getCooldownQ() const { return m_cooldownQ; }
float Champion::getCooldownE() const { return m_cooldownE; }

bool Champion::isBattleSurgeActive() const { return m_isBattleSurgeActive; }
float Champion::getBattleSurgeTimeRemaining() const { return m_battleSurgeTimer; }

void Champion::updateAbilityCooldowns(float deltaTime)
{
    if (m_cooldownQ > 0.0f)
    {
        m_cooldownQ = std::max(0.0f, m_cooldownQ - deltaTime);
    }
    if (m_cooldownE > 0.0f)
    {
        m_cooldownE = std::max(0.0f, m_cooldownE - deltaTime);
    }
}

void Champion::updateManaRegen(float deltaTime)
{
    // Flat per-second mana regen. Caps at maxMana.
    const float regen = GameConstants::kChampionManaRegenPerSecond * deltaTime;
    m_stats.currentMana = std::min(m_stats.maxMana, m_stats.currentMana + regen);
}

void Champion::updateHealthRegen(float deltaTime)
{
    // Detect damage this frame by comparing HP to last frame. If HP
    // dropped, reset the out-of-combat timer; otherwise advance it.
    // Healing above the delay threshold prevents the AI from getting
    // permanently stuck at low HP after a retreat.
    if (m_stats.currentHealth < m_lastHealth)
    {
        m_timeSinceDamage = 0.0f;
    }
    else
    {
        m_timeSinceDamage += deltaTime;
    }

    if (m_timeSinceDamage >= GameConstants::kOutOfCombatDelay
        && m_stats.currentHealth < m_stats.maxHealth)
    {
        const float regen = GameConstants::kChampionHealthRegenPerSecond * deltaTime;
        m_stats.currentHealth = std::min(m_stats.maxHealth,
                                         m_stats.currentHealth + regen);
    }

    m_lastHealth = m_stats.currentHealth;
}

void Champion::updateBattleSurge(float deltaTime)
{
    if (!m_isBattleSurgeActive) return;

    m_battleSurgeTimer -= deltaTime;
    if (m_battleSurgeTimer <= 0.0f)
    {
        endBattleSurge();
    }
}

void Champion::startBattleSurge()
{
    if (m_isBattleSurgeActive)
    {
        // Re-cast while already surging: end cleanly first so the
        // bonuses don't stack and the duration is refreshed.
        endBattleSurge();
    }

    m_stats.moveSpeed    += GameConstants::kBattleSurgeMoveBonus;
    m_stats.attackDamage += GameConstants::kBattleSurgeDamageBonus;

    m_isBattleSurgeActive = true;
    m_battleSurgeTimer = GameConstants::kBattleSurgeDuration;
}

void Champion::endBattleSurge()
{
    if (!m_isBattleSurgeActive) return;

    m_stats.moveSpeed    -= GameConstants::kBattleSurgeMoveBonus;
    m_stats.attackDamage -= GameConstants::kBattleSurgeDamageBonus;

    m_isBattleSurgeActive = false;
    m_battleSurgeTimer = 0.0f;
}
