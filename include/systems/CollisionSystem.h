#ifndef RIFTROGUE_COLLISIONSYSTEM_H
#define RIFTROGUE_COLLISIONSYSTEM_H

#include <SDL.h>

#include "entities/Unit.h"
#include "utils/Vector2.h"

class CollisionSystem
{
public:
    static bool intersects(const SDL_FRect& a, const SDL_FRect& b);
    static bool intersects(const Entity& a, const Entity& b);

    static float distanceBetween(const Entity& a, const Entity& b);
    static bool isWithinRange(const Entity& a, const Entity& b, float range);

    static bool isPointInsideRect(const Vector2& point, const SDL_FRect& rect);
};

#endif
