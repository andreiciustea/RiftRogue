#include "systems/Map.h"

#include "data/GameConstants.h"

Map::Map()
    : Map(1280.0f, 720.0f)
{
}

Map::Map(float width, float height)
    : m_width(width),
      m_height(height),
      // Lane spans the middle 80% of the map width, centered vertically.
      m_lane(140.0f, (height * 0.5f) - 60.0f, width - 280.0f, 120.0f)
{
}

void Map::render(SDL_Renderer* renderer) const
{
    if (renderer == nullptr)
    {
        return;
    }

    // Clear to background color.
    SDL_SetRenderDrawColor(renderer,
        GameConstants::kWindowBgR,
        GameConstants::kWindowBgG,
        GameConstants::kWindowBgB,
        255);
    SDL_RenderClear(renderer);

    // Draw the lane.
    SDL_FRect laneRect = m_lane.getBounds();
    SDL_SetRenderDrawColor(renderer,
        GameConstants::kLaneR,
        GameConstants::kLaneG,
        GameConstants::kLaneB,
        255);
    SDL_RenderFillRectF(renderer, &laneRect);
}

const Lane& Map::getLane() const
{
    return m_lane;
}

Lane& Map::getLane()
{
    return m_lane;
}

float Map::getWidth() const
{
    return m_width;
}

float Map::getHeight() const
{
    return m_height;
}
