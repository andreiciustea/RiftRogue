#include "systems/Lane.h"

namespace
{
    // All positional offsets for lane landmarks. Kept in one place so the
    // lane layout is easy to read at a glance and easy to tune.
    constexpr float kMinionSpawnInset      = 20.0f;
    constexpr float kMinionSpawnYOffset    = 12.0f;
    constexpr float kChampionSpawnOutset   = 70.0f;
    constexpr float kChampionSpawnYOffset  = 18.0f;
    constexpr float kBaseOutset            = 100.0f;
    constexpr float kBaseYOffset           = 48.0f;
    constexpr float kTowerYOffset          = 34.0f;
    constexpr float kOuterTowerInset       = 200.0f;
    constexpr float kInnerTowerInset       = 70.0f;
    constexpr float kRedMinionSpawnInset   = 44.0f;
    constexpr float kRedBaseInset          = 44.0f;
    constexpr float kRedOuterTowerInset    = 234.0f;
    constexpr float kRedInnerTowerInset    = 104.0f;
    constexpr float kRedChampionSpawnInset = 34.0f;
}

Lane::Lane()
    : Lane(120.0f, 300.0f, 1040.0f, 120.0f)
{
}

Lane::Lane(float x, float y, float width, float height)
{
    m_bounds.x = x;
    m_bounds.y = y;
    m_bounds.w = width;
    m_bounds.h = height;

    const float centerY = y + (height * 0.5f);
    const float rightEdge = x + width;

    m_blueMinionSpawn = Vector2(x + kMinionSpawnInset, centerY - kMinionSpawnYOffset);
    m_redMinionSpawn  = Vector2(rightEdge - kRedMinionSpawnInset, centerY - kMinionSpawnYOffset);

    m_blueChampionSpawn = Vector2(x - kChampionSpawnOutset, centerY - kChampionSpawnYOffset);
    m_redChampionSpawn  = Vector2(rightEdge + kRedChampionSpawnInset, centerY - kChampionSpawnYOffset);

    m_blueBasePosition = Vector2(x - kBaseOutset, centerY - kBaseYOffset);
    m_redBasePosition  = Vector2(rightEdge + kRedBaseInset, centerY - kBaseYOffset);

    m_blueOuterTowerPosition = Vector2(x + kOuterTowerInset, centerY - kTowerYOffset);
    m_blueInnerTowerPosition = Vector2(x + kInnerTowerInset, centerY - kTowerYOffset);
    m_redOuterTowerPosition  = Vector2(rightEdge - kRedOuterTowerInset, centerY - kTowerYOffset);
    m_redInnerTowerPosition  = Vector2(rightEdge - kRedInnerTowerInset, centerY - kTowerYOffset);
}

SDL_FRect Lane::getBounds() const
{
    return m_bounds;
}

float Lane::getCenterY() const
{
    return m_bounds.y + (m_bounds.h * 0.5f);
}

Vector2 Lane::getBlueMinionSpawn() const      { return m_blueMinionSpawn; }
Vector2 Lane::getRedMinionSpawn() const       { return m_redMinionSpawn; }
Vector2 Lane::getBlueChampionSpawn() const    { return m_blueChampionSpawn; }
Vector2 Lane::getRedChampionSpawn() const     { return m_redChampionSpawn; }
Vector2 Lane::getBlueBasePosition() const     { return m_blueBasePosition; }
Vector2 Lane::getRedBasePosition() const      { return m_redBasePosition; }
Vector2 Lane::getBlueOuterTowerPosition() const { return m_blueOuterTowerPosition; }
Vector2 Lane::getBlueInnerTowerPosition() const { return m_blueInnerTowerPosition; }
Vector2 Lane::getRedOuterTowerPosition() const  { return m_redOuterTowerPosition; }
Vector2 Lane::getRedInnerTowerPosition() const  { return m_redInnerTowerPosition; }

Vector2 Lane::getDirectionForTeam(Team team) const
{
    // Blue advances rightward (positive x), red leftward (negative x).
    // Neutral has no preferred direction.
    if (team == Team::Blue) return Vector2(1.0f, 0.0f);
    if (team == Team::Red)  return Vector2(-1.0f, 0.0f);
    return Vector2(0.0f, 0.0f);
}
