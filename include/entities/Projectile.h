#ifndef RIFTROGUE_PROJECTILE_H
#define RIFTROGUE_PROJECTILE_H

#include <SDL.h>

#include "data/Enums.h"
#include "utils/Vector2.h"

class Unit;

class Projectile
{
public:
    Projectile();
    Projectile(const Vector2& position,
               const Vector2& velocity,
               Team team,
               float damage,
               float radius,
               bool heavyShot,
               Unit* attacker = nullptr);

    void update(float deltaTime);
    void render(SDL_Renderer* renderer) const;

    Vector2 getPosition() const;
    void setPosition(const Vector2& position);

    Team getTeam() const;
    float getDamage() const;
    float getRadius() const;

    // Unit that fired this projectile, or nullptr. Used for gold/kill
    // credit. Non-owning the attacker can die mid-flight.
    Unit* getAttacker() const;

    bool isActive() const;
    void deactivate();

    SDL_FRect getBounds() const;
    bool isHeavyShot() const;

private:
    Vector2 m_position;
    Vector2 m_velocity;
    Team m_team;
    float m_damage;
    float m_radius;
    bool m_active;
    bool m_heavyShot;
    Unit* m_attacker;
};

#endif
