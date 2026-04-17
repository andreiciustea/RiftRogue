#ifndef RIFTROGUE_MAP_H
#define RIFTROGUE_MAP_H

#include <SDL.h>

#include "systems/Lane.h"

class Map
{
public:
    Map();
    Map(float width, float height);

    void render(SDL_Renderer* renderer) const;

    const Lane& getLane() const;
    Lane& getLane();

    float getWidth() const;
    float getHeight() const;

private:
    float m_width;
    float m_height;
    Lane m_lane;
};

#endif
