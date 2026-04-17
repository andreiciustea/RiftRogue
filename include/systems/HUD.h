#ifndef RIFTROGUE_HUD_H
#define RIFTROGUE_HUD_H

#include <SDL.h>

class Game;

// In-game overlay: match timer, player HP/mana/gold, cooldown
// indicators, base health bars, victory/defeat/paused banners.
// Draws with SDL primitives and a tiny embedded bitmap font so we
// don't need SDL_ttf or a font asset.
//
// HUD only reads from Game (via const getters). It never mutates
// anything, which keeps the render pipeline easy to reason about.
class HUD
{
public:
    HUD();

    // Call once per frame after world rendering and before
    // SDL_RenderPresent (Game handles the present itself).
    void render(SDL_Renderer* renderer, const Game& game) const;

private:
    void renderMatchTimer(SDL_Renderer* renderer, const Game& game) const;
    void renderBaseBars(SDL_Renderer* renderer, const Game& game) const;
    void renderPlayerStatus(SDL_Renderer* renderer, const Game& game) const;
    void renderCooldownIndicator(SDL_Renderer* renderer, const Game& game) const;
    void renderMatchEndBanner(SDL_Renderer* renderer, const Game& game) const;
    void renderPausedIndicator(SDL_Renderer* renderer, const Game& game) const;
};

#endif
