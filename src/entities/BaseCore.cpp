#include "entities/BaseCore.h"

#include <algorithm>

#include "data/GameConstants.h"

BaseCore::BaseCore()
    : Unit(),
      m_isAttackable(false)
{
    m_unitType = UnitType::BaseCore;
    m_width = GameConstants::kBaseWidth;
    m_height = GameConstants::kBaseHeight;
}

BaseCore::BaseCore(const Vector2& position,
                   Team team,
                   const Stats& stats)
    : Unit(position,
           GameConstants::kBaseWidth,
           GameConstants::kBaseHeight,
           team,
           UnitType::BaseCore,
           stats),
      m_isAttackable(false)
{
}

void BaseCore::update(float deltaTime)
{
    // Bases don't move or attack; just tick the base class so the
    // attack cooldown timer (unused here) stays consistent.
    Unit::update(deltaTime);
}

void BaseCore::render(SDL_Renderer* renderer) const
{
    if (!m_active || renderer == nullptr)
    {
        return;
    }

    SDL_FRect body = getBounds();

    // Base body color. Dimmer when it isn't currently attackable - a
    // visual cue that towers are still shielding the structure.
    if (m_isAttackable)
    {
        if (m_team == Team::Blue)      SDL_SetRenderDrawColor(renderer, 60,  120, 255, 255);
        else if (m_team == Team::Red)  SDL_SetRenderDrawColor(renderer, 255, 80,  80,  255);
        else                           SDL_SetRenderDrawColor(renderer, 170, 170, 170, 255);
    }
    else
    {
        // Muted tones: still recognizable as the team's base, but clearly
        // signals "you can't damage this right now".
        if (m_team == Team::Blue)      SDL_SetRenderDrawColor(renderer, 40,  70,  130, 255);
        else if (m_team == Team::Red)  SDL_SetRenderDrawColor(renderer, 130, 50,  50,  255);
        else                           SDL_SetRenderDrawColor(renderer, 90,  90,  90,  255);
    }

    SDL_RenderFillRectF(renderer, &body);

    // Outline. Use white when attackable, gray when not extra readability.
    if (m_isAttackable)
    {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    }
    else
    {
        SDL_SetRenderDrawColor(renderer, 140, 140, 140, 255);
    }
    SDL_RenderDrawRectF(renderer, &body);

    // Larger health bar to distinguish the base from towers/minions.
    const float barWidth = m_width;
    const float barHeight = 8.0f;
    const float barX = m_position.x;
    const float barY = m_position.y - 12.0f;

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
    SDL_SetRenderDrawColor(renderer, 60, 230, 90, 255);
    SDL_RenderFillRectF(renderer, &healthBar);
}

bool BaseCore::isDestroyed() const
{
    return !isAlive();
}

void BaseCore::setAttackable(bool attackable)
{
    m_isAttackable = attackable;
}

bool BaseCore::isAttackable() const
{
    return m_isAttackable;
}
