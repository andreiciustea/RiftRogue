#include "entities/Entity.h"

Entity::Entity()
    : m_position(0.0f, 0.0f),
      m_width(0.0f),
      m_height(0.0f),
      m_team(Team::Neutral),
      m_unitType(UnitType::Unknown),
      m_active(true)
{
}

Entity::Entity(const Vector2& position, float width, float height, Team team, UnitType unitType)
    : m_position(position),
      m_width(width),
      m_height(height),
      m_team(team),
      m_unitType(unitType),
      m_active(true)
{
}

void Entity::update(float deltaTime)
{
    (void)deltaTime;
}

void Entity::render(SDL_Renderer* renderer) const
{
    if (!m_active || renderer == nullptr)
    {
        return;
    }

    SDL_FRect rect = getBounds();

    switch (m_team)
    {
    case Team::Blue:
        SDL_SetRenderDrawColor(renderer, 80, 140, 255, 255);
        break;
    case Team::Red:
        SDL_SetRenderDrawColor(renderer, 255, 100, 100, 255);
        break;
    case Team::Neutral:
    default:
        SDL_SetRenderDrawColor(renderer, 180, 180, 180, 255);
        break;
    }

    SDL_RenderFillRectF(renderer, &rect);
}

Vector2 Entity::getPosition() const
{
    return m_position;
}

void Entity::setPosition(const Vector2& position)
{
    m_position = position;
}

float Entity::getWidth() const
{
    return m_width;
}

float Entity::getHeight() const
{
    return m_height;
}

void Entity::setSize(float width, float height)
{
    m_width = width;
    m_height = height;
}

Team Entity::getTeam() const
{
    return m_team;
}

void Entity::setTeam(Team team)
{
    m_team = team;
}

UnitType Entity::getUnitType() const
{
    return m_unitType;
}

void Entity::setUnitType(UnitType unitType)
{
    m_unitType = unitType;
}

bool Entity::isActive() const
{
    return m_active;
}

void Entity::setActive(bool active)
{
    m_active = active;
}

SDL_FRect Entity::getBounds() const
{
    return SDL_FRect{ m_position.x, m_position.y, m_width, m_height };
}

Vector2 Entity::getCenter() const
{
    return Vector2(
        m_position.x + (m_width * 0.5f),
        m_position.y + (m_height * 0.5f)
    );
}
