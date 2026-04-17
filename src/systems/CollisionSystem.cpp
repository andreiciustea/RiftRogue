#include "systems/CollisionSystem.h"

bool CollisionSystem::intersects(const SDL_FRect& a, const SDL_FRect& b)
{
    // Standard separating-axis check for AABBs: overlap happens when
    // neither box is entirely to one side of the other on either axis.
    return !(a.x + a.w < b.x ||
             b.x + b.w < a.x ||
             a.y + a.h < b.y ||
             b.y + b.h < a.y);
}

bool CollisionSystem::intersects(const Entity& a, const Entity& b)
{
    return intersects(a.getBounds(), b.getBounds());
}

float CollisionSystem::distanceBetween(const Entity& a, const Entity& b)
{
    return a.getCenter().distanceTo(b.getCenter());
}

bool CollisionSystem::isWithinRange(const Entity& a, const Entity& b, float range)
{
    // Use squared distance to avoid a sqrt when we only need a comparison.
    const float rangeSq = range * range;
    return a.getCenter().distanceSquaredTo(b.getCenter()) <= rangeSq;
}

bool CollisionSystem::isPointInsideRect(const Vector2& point, const SDL_FRect& rect)
{
    return point.x >= rect.x &&
           point.x <= rect.x + rect.w &&
           point.y >= rect.y &&
           point.y <= rect.y + rect.h;
}
