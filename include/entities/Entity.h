#ifndef RIFTROGUE_ENTITY_H
#define RIFTROGUE_ENTITY_H

#include <SDL.h>

#include "data/Enums.h"
#include "utils/Vector2.h"

class Entity
{
public:
    Entity();
    Entity(const Vector2& position, float width, float height, Team team, UnitType unitType);
    virtual ~Entity() = default;

    virtual void update(float deltaTime);
    virtual void render(SDL_Renderer* renderer) const;

    Vector2 getPosition() const;
    void setPosition(const Vector2& position);

    float getWidth() const;
    float getHeight() const;
    void setSize(float width, float height);

    Team getTeam() const;
    void setTeam(Team team);

    UnitType getUnitType() const;
    void setUnitType(UnitType unitType);

    bool isActive() const;
    void setActive(bool active);

    SDL_FRect getBounds() const;
    Vector2 getCenter() const;

protected:
    Vector2 m_position;
    float m_width;
    float m_height;
    Team m_team;
    UnitType m_unitType;
    bool m_active;
};

#endif
