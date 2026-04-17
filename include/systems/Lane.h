#ifndef RIFTROGUE_LANE_H
#define RIFTROGUE_LANE_H

#include <SDL.h>

#include "data/Enums.h"
#include "utils/Vector2.h"

class Lane
{
public:
    Lane();
    Lane(float x, float y, float width, float height);

    SDL_FRect getBounds() const;

    float getCenterY() const;

    Vector2 getBlueMinionSpawn() const;
    Vector2 getRedMinionSpawn() const;

    Vector2 getBlueChampionSpawn() const;
    Vector2 getRedChampionSpawn() const;

    Vector2 getBlueBasePosition() const;
    Vector2 getRedBasePosition() const;

    Vector2 getBlueOuterTowerPosition() const;
    Vector2 getBlueInnerTowerPosition() const;
    Vector2 getRedOuterTowerPosition() const;
    Vector2 getRedInnerTowerPosition() const;

    Vector2 getDirectionForTeam(Team team) const;

private:
    SDL_FRect m_bounds;

    Vector2 m_blueMinionSpawn;
    Vector2 m_redMinionSpawn;

    Vector2 m_blueChampionSpawn;
    Vector2 m_redChampionSpawn;

    Vector2 m_blueBasePosition;
    Vector2 m_redBasePosition;

    Vector2 m_blueOuterTowerPosition;
    Vector2 m_blueInnerTowerPosition;
    Vector2 m_redOuterTowerPosition;
    Vector2 m_redInnerTowerPosition;
};

#endif
