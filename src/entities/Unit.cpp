#include "entities/Unit.h"

#include <algorithm>

Unit::Unit()
    : Entity(),
      m_stats(),
      m_attackTimer(0.0f),
      m_lastDamager(nullptr)
{
}

Unit::Unit(const Vector2& position,
           float width,
           float height,
           Team team,
           UnitType unitType,
           const Stats& stats)
    : Entity(position, width, height, team, unitType),
      m_stats(stats),
      m_attackTimer(0.0f),
      m_lastDamager(nullptr)
{
}

void Unit::update(float deltaTime)
{
    if (!m_active)
    {
        return;
    }

    reduceAttackCooldown(deltaTime);
}

void Unit::render(SDL_Renderer* renderer) const
{
    if (!m_active || renderer == nullptr)
    {
        return;
    }

    Entity::render(renderer);

    // Health bar drawn above the unit's body.
    const float barWidth = m_width;
    const float barHeight = 6.0f;
    const float barX = m_position.x;
    const float barY = m_position.y - 10.0f;

    SDL_FRect backgroundBar{ barX, barY, barWidth, barHeight };
    SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
    SDL_RenderFillRectF(renderer, &backgroundBar);

    float healthPercent = 0.0f;
    if (m_stats.maxHealth > 0.0f)
    {
        healthPercent = m_stats.currentHealth / m_stats.maxHealth;
    }
    healthPercent = std::clamp(healthPercent, 0.0f, 1.0f);

    SDL_FRect healthBar{
        barX,
        barY,
        barWidth * healthPercent,
        barHeight
    };

    SDL_SetRenderDrawColor(renderer, 50, 220, 80, 255);
    SDL_RenderFillRectF(renderer, &healthBar);
}

void Unit::takeDamage(float rawDamage)
{
    takeDamage(rawDamage, nullptr);
}

void Unit::takeDamage(float rawDamage, Unit* attacker)
{
    if (!isAlive() || rawDamage <= 0.0f)
    {
        return;
    }

    if (attacker != nullptr)
    {
        m_lastDamager = attacker;
    }

    const float finalDamage = calculateDamageTaken(rawDamage);
    m_stats.currentHealth -= finalDamage;

    if (m_stats.currentHealth <= 0.0f)
    {
        m_stats.currentHealth = 0.0f;
        handleDeath();
    }
}

Unit* Unit::getLastDamager() const
{
    return m_lastDamager;
}

void Unit::clearLastDamager()
{
    m_lastDamager = nullptr;
}

void Unit::heal(float amount)
{
    if (!isAlive() || amount <= 0.0f)
    {
        return;
    }

    m_stats.currentHealth = std::min(m_stats.currentHealth + amount, m_stats.maxHealth);
}

bool Unit::isAlive() const
{
    return m_active && m_stats.currentHealth > 0.0f;
}

bool Unit::canAttack() const
{
    return isAlive() && m_attackTimer <= 0.0f;
}

void Unit::resetAttackTimer()
{
    m_attackTimer = m_stats.attackCooldown;
}

void Unit::reduceAttackCooldown(float deltaTime)
{
    if (m_attackTimer > 0.0f)
    {
        m_attackTimer = std::max(0.0f, m_attackTimer - deltaTime);
    }
}

Stats& Unit::getStats()
{
    return m_stats;
}

const Stats& Unit::getStats() const
{
    return m_stats;
}

void Unit::setStats(const Stats& stats)
{
    m_stats = stats;
}

float Unit::calculateDamageTaken(float rawDamage) const
{
    // MOBA-style armor curve: each point of armor = +1% effective HP.
    // Clamp armor at 0 so negative values don't flip the sign.
    const float safeArmor = std::max(0.0f, m_stats.armor);
    const float armorFactor = 100.0f / (100.0f + safeArmor);
    const float finalDamage = rawDamage * armorFactor;

    // Floor at 1 damage so enormous armor stacks don't make a unit
    // unkillable.
    return std::max(1.0f, finalDamage);
}

void Unit::handleDeath()
{
    m_active = false;
}
