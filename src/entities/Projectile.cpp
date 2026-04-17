#include "entities/Projectile.h"

Projectile::Projectile()
    : m_position(0.0f, 0.0f),
      m_velocity(0.0f, 0.0f),
      m_team(Team::Neutral),
      m_damage(0.0f),
      m_radius(4.0f),
      m_active(false),
      m_heavyShot(false),
      m_attacker(nullptr)
{
}

Projectile::Projectile(const Vector2& position,
                       const Vector2& velocity,
                       Team team,
                       float damage,
                       float radius,
                       bool heavyShot,
                       Unit* attacker)
    : m_position(position),
      m_velocity(velocity),
      m_team(team),
      m_damage(damage),
      m_radius(radius),
      m_active(true),
      m_heavyShot(heavyShot),
      m_attacker(attacker)
{
}

void Projectile::update(float deltaTime)
{
    if (!m_active)
    {
        return;
    }

    m_position += m_velocity * deltaTime;
}

void Projectile::render(SDL_Renderer* renderer) const
{
    if (!m_active || renderer == nullptr)
    {
        return;
    }

    SDL_FRect rect = getBounds();

    // Blue team colors are cool, red team colors are warm. Heavy shots
    // (siege) are a brighter tint so they stand out at a glance.
    if (m_team == Team::Blue)
    {
        if (m_heavyShot) SDL_SetRenderDrawColor(renderer, 120, 200, 255, 255);
        else             SDL_SetRenderDrawColor(renderer, 80,  160, 255, 255);
    }
    else if (m_team == Team::Red)
    {
        if (m_heavyShot) SDL_SetRenderDrawColor(renderer, 255, 190, 130, 255);
        else             SDL_SetRenderDrawColor(renderer, 255, 140, 100, 255);
    }
    else
    {
        SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
    }

    SDL_RenderFillRectF(renderer, &rect);
}

Vector2 Projectile::getPosition() const
{
    return m_position;
}

void Projectile::setPosition(const Vector2& position)
{
    m_position = position;
}

Team Projectile::getTeam() const
{
    return m_team;
}

float Projectile::getDamage() const
{
    return m_damage;
}

float Projectile::getRadius() const
{
    return m_radius;
}

bool Projectile::isActive() const
{
    return m_active;
}

void Projectile::deactivate()
{
    m_active = false;
}

SDL_FRect Projectile::getBounds() const
{
    return SDL_FRect{
        m_position.x - m_radius,
        m_position.y - m_radius,
        m_radius * 2.0f,
        m_radius * 2.0f
    };
}

bool Projectile::isHeavyShot() const
{
    return m_heavyShot;
}

Unit* Projectile::getAttacker() const
{
    return m_attacker;
}
