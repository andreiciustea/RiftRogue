#include "entities/Tower.h"

#include <algorithm>

#include "data/GameConstants.h"

Tower::Tower()
    : Unit(),
      m_attackRadius(220.0f),
      m_currentTarget(nullptr)
{
    m_unitType = UnitType::Tower;
    m_width = GameConstants::kTowerWidth;
    m_height = GameConstants::kTowerHeight;
}

Tower::Tower(const Vector2& position,
             Team team,
             const Stats& stats,
             float attackRadius)
    : Unit(position,
           GameConstants::kTowerWidth,
           GameConstants::kTowerHeight,
           team,
           UnitType::Tower,
           stats),
      m_attackRadius(attackRadius),
      m_currentTarget(nullptr)
{
}

void Tower::update(float deltaTime)
{
    Unit::update(deltaTime);

    if (!isAlive())
    {
        return;
    }

    // Targeting and attacks are driven externally by Game::updateTowers
    // and Game::resolveTowerCombat.
}

void Tower::render(SDL_Renderer* renderer) const
{
    if (!m_active || renderer == nullptr)
    {
        return;
    }

    SDL_FRect body = getBounds();

    if (m_team == Team::Blue)      SDL_SetRenderDrawColor(renderer, 80,  140, 255, 255);
    else if (m_team == Team::Red)  SDL_SetRenderDrawColor(renderer, 255, 100, 100, 255);
    else                           SDL_SetRenderDrawColor(renderer, 160, 160, 160, 255);

    SDL_RenderFillRectF(renderer, &body);

    // Outline for readability.
    SDL_SetRenderDrawColor(renderer, 230, 230, 230, 255);
    SDL_RenderDrawRectF(renderer, &body);

    // Health bar above the tower.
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

    SDL_FRect healthBar{ barX, barY, barWidth * healthPercent, barHeight };
    SDL_SetRenderDrawColor(renderer, 50, 220, 80, 255);
    SDL_RenderFillRectF(renderer, &healthBar);
}

float Tower::getAttackRadius() const
{
    return m_attackRadius;
}

void Tower::setAttackRadius(float attackRadius)
{
    m_attackRadius = attackRadius;
}

bool Tower::isTargetInRange(const Unit* target) const
{
    if (target == nullptr || !target->isAlive())
    {
        return false;
    }

    // Squared distance comparison avoids a sqrt call.
    const float radiusSq = m_attackRadius * m_attackRadius;
    return getCenter().distanceSquaredTo(target->getCenter()) <= radiusSq;
}

void Tower::setCurrentTarget(Unit* target)
{
    m_currentTarget = target;
}

Unit* Tower::getCurrentTarget() const
{
    return m_currentTarget;
}

void Tower::clearCurrentTarget()
{
    m_currentTarget = nullptr;
}

bool Tower::canKeepTarget(const Unit* target) const
{
    // Same shape as Minion::canKeepTarget / Champion::canKeepTarget but
    // without the "keep-range bonus" since towers have no positional
    // uncertainty - they don't move.
    if (target == nullptr)                      return false;
    if (!isAlive() || !target->isAlive())       return false;
    if (target->getTeam() == getTeam())         return false;
    if (target->getTeam() == Team::Neutral)     return false;
    return isTargetInRange(target);
}
