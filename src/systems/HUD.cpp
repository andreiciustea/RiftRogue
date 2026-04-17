#include "systems/HUD.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/Game.h"
#include "entities/BaseCore.h"
#include "entities/Champion.h"
#include "systems/BitmapFont.h"

namespace
{
    // Helper: format match time as MM:SS.
    std::string formatMatchTime(float seconds)
    {
        const int total = std::max(0, static_cast<int>(seconds));
        const int minutes = total / 60;
        const int secs    = total % 60;

        std::string out;
        out.reserve(5);
        out.push_back(static_cast<char>('0' + (minutes / 10) % 10));
        out.push_back(static_cast<char>('0' + minutes % 10));
        out.push_back(':');
        out.push_back(static_cast<char>('0' + secs / 10));
        out.push_back(static_cast<char>('0' + secs % 10));
        return out;
    }

    // Helper: format a non-negative integer as a decimal string. Used
    // for HP/mana/gold readouts.
    std::string formatInt(int value)
    {
        if (value < 0) value = 0;
        return std::to_string(value);
    }

    // HUD panel background: a dark fill with a lighter outline so text
    // stays readable against any lane colour.
    void drawPanel(SDL_Renderer* renderer, float x, float y, float w, float h)
    {
        SDL_FRect rect{ x, y, w, h };
        SDL_SetRenderDrawColor(renderer, 20, 20, 30, 210);
        SDL_RenderFillRectF(renderer, &rect);
        SDL_SetRenderDrawColor(renderer, 120, 120, 140, 255);
        SDL_RenderDrawRectF(renderer, &rect);
    }

    // Draw a filled bar with a colored fill, backing track, and border.
    // `fillRatio` is clamped to [0, 1]. Used for HP, mana, and cooldown.
    void drawBar(SDL_Renderer* renderer,
                 float x, float y, float w, float h,
                 float fillRatio,
                 Uint8 fr, Uint8 fg, Uint8 fb)
    {
        fillRatio = std::clamp(fillRatio, 0.0f, 1.0f);

        // Backing track (dark gray).
        SDL_FRect track{ x, y, w, h };
        SDL_SetRenderDrawColor(renderer, 40, 40, 50, 255);
        SDL_RenderFillRectF(renderer, &track);

        // Fill.
        SDL_FRect fill{ x, y, w * fillRatio, h };
        SDL_SetRenderDrawColor(renderer, fr, fg, fb, 255);
        SDL_RenderFillRectF(renderer, &fill);

        // Outline.
        SDL_SetRenderDrawColor(renderer, 180, 180, 190, 255);
        SDL_RenderDrawRectF(renderer, &track);
    }
}

HUD::HUD() = default;

void HUD::render(SDL_Renderer* renderer, const Game& game) const
{
    if (renderer == nullptr) return;

    // Draw order: bars/timer first, then player panel, cooldowns and
    // paused indicator, match-end banner last so it sits on top of
    // everything (including the colour overlay from Game::render).
    renderMatchTimer(renderer, game);
    renderBaseBars(renderer, game);
    renderPlayerStatus(renderer, game);
    renderCooldownIndicator(renderer, game);
    renderPausedIndicator(renderer, game);
    renderMatchEndBanner(renderer, game);
}

// Top-center: match timer
void HUD::renderMatchTimer(SDL_Renderer* renderer, const Game& game) const
{
    const std::string timeStr = formatMatchTime(game.getMatchTimeSeconds());
    const int scale = 3; // 15x21 pixel glyphs
    const int textWidth = BitmapFont::measureText(timeStr, scale);

    const float centerX = game.getWindowWidth() * 0.5f;
    const float panelW = textWidth + 32.0f;
    const float panelH = BitmapFont::kGlyphHeight * scale + 18.0f;
    const float panelX = centerX - panelW * 0.5f;
    const float panelY = 12.0f;

    drawPanel(renderer, panelX, panelY, panelW, panelH);

    const float textX = panelX + (panelW - textWidth) * 0.5f;
    const float textY = panelY + 9.0f;
    BitmapFont::drawText(renderer, timeStr, textX, textY, scale, 255, 255, 255);
}

// Top-center below timer: tiny blue/red base HP bars
void HUD::renderBaseBars(SDL_Renderer* renderer, const Game& game) const
{
    const BaseCore& blue = game.getBlueBase();
    const BaseCore& red  = game.getRedBase();

    const float barW = 120.0f;
    const float barH = 10.0f;
    const float gap = 20.0f;
    const float totalW = barW * 2 + gap;
    const float centerX = game.getWindowWidth() * 0.5f;
    const float y = 12.0f + (BitmapFont::kGlyphHeight * 3 + 18.0f) + 8.0f;

    // Blue base on the left.
    const float blueHpRatio = (blue.getStats().maxHealth > 0.0f)
        ? blue.getStats().currentHealth / blue.getStats().maxHealth
        : 0.0f;
    drawBar(renderer,
            centerX - totalW * 0.5f, y, barW, barH,
            blueHpRatio,
            80, 140, 255);

    // Red base on the right.
    const float redHpRatio = (red.getStats().maxHealth > 0.0f)
        ? red.getStats().currentHealth / red.getStats().maxHealth
        : 0.0f;
    drawBar(renderer,
            centerX - totalW * 0.5f + barW + gap, y, barW, barH,
            redHpRatio,
            255, 100, 100);

    // Small team label above each bar (B / R in a single glyph each).
    BitmapFont::drawText(renderer, "B",
                         centerX - totalW * 0.5f, y - 14.0f, 1,
                         120, 180, 255);
    BitmapFont::drawText(renderer, "R",
                         centerX - totalW * 0.5f + barW + gap, y - 14.0f, 1,
                         255, 160, 160);
}

// Bottom-left: player HP / mana bars + gold
void HUD::renderPlayerStatus(SDL_Renderer* renderer, const Game& game) const
{
    const Champion& player = game.getPlayerChampion();

    const float panelX = 16.0f;
    const float panelH = 92.0f;
    const float panelW = 280.0f;
    const float panelY = game.getWindowHeight() - panelH - 16.0f;

    drawPanel(renderer, panelX, panelY, panelW, panelH);

    const float contentX = panelX + 10.0f;
    float cursorY = panelY + 10.0f;

    // Gold line (top of panel)
    const std::string goldStr = "GOLD: " + formatInt(player.getGold());
    BitmapFont::drawText(renderer, goldStr, contentX, cursorY, 2,
                         255, 215, 90);
    cursorY += BitmapFont::kGlyphHeight * 2 + 8.0f;

    // HP bar
    const float hpCurr = std::max(0.0f, player.getStats().currentHealth);
    const float hpMax  = std::max(1.0f, player.getStats().maxHealth);
    const float hpRatio = hpCurr / hpMax;

    const float barW = panelW - 20.0f;
    const float barH = 14.0f;

    drawBar(renderer, contentX, cursorY, barW, barH, hpRatio, 80, 220, 100);
    const std::string hpText = formatInt(static_cast<int>(hpCurr)) + "/" +
                               formatInt(static_cast<int>(hpMax));
    const int hpTextW = BitmapFont::measureText(hpText, 1);
    BitmapFont::drawText(renderer, hpText,
                         contentX + barW - hpTextW - 4.0f,
                         cursorY + 3.0f, 1,
                         255, 255, 255);
    cursorY += barH + 6.0f;

    // Mana bar
    const float manaCurr = std::max(0.0f, player.getStats().currentMana);
    const float manaMax  = std::max(1.0f, player.getStats().maxMana);
    const float manaRatio = manaCurr / manaMax;

    drawBar(renderer, contentX, cursorY, barW, barH, manaRatio, 80, 160, 255);
    const std::string manaText = formatInt(static_cast<int>(manaCurr)) + "/" +
                                 formatInt(static_cast<int>(manaMax));
    const int manaTextW = BitmapFont::measureText(manaText, 1);
    BitmapFont::drawText(renderer, manaText,
                         contentX + barW - manaTextW - 4.0f,
                         cursorY + 3.0f, 1,
                         255, 255, 255);
}

// Bottom-right: attack + ability cooldown indicators
void HUD::renderCooldownIndicator(SDL_Renderer* renderer, const Game& game) const
{
    // Three small squares: AA, Q, E. Bright when ready, dark when on
    // cooldown. Consistent visual language keeps them easy to scan.
    const Champion& player = game.getPlayerChampion();

    const float size = 48.0f;
    const float spacing = 10.0f;
    const float totalW = size * 3.0f + spacing * 2.0f;
    const float baseX = game.getWindowWidth() - totalW - 24.0f;
    const float y = game.getWindowHeight() - size - 24.0f;

    // One shared dark backdrop behind all three so they look like a
    // bar group rather than three disconnected widgets.
    drawPanel(renderer, baseX - 6.0f, y - 6.0f, totalW + 12.0f, size + 12.0f);

    auto drawIndicator = [&](float x, bool ready, Uint8 readyR, Uint8 readyG, Uint8 readyB,
                             const char* label)
    {
        SDL_FRect inner{ x, y, size, size };
        if (ready && player.isAlive())
        {
            SDL_SetRenderDrawColor(renderer, readyR, readyG, readyB, 255);
        }
        else
        {
            SDL_SetRenderDrawColor(renderer, 60, 60, 70, 255);
        }
        SDL_RenderFillRectF(renderer, &inner);
        SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
        SDL_RenderDrawRectF(renderer, &inner);

        // Big label inside the box so the player can see which ability
        // is ready at a glance without reading the key hint above.
        const int labelScale = 3;
        const int labelW = BitmapFont::measureText(label, labelScale);
        const int labelH = BitmapFont::kGlyphHeight * labelScale;
        BitmapFont::drawText(renderer, label,
                             x + (size - labelW) * 0.5f,
                             y + (size - labelH) * 0.5f,
                             labelScale,
                             30, 30, 30);
    };

    // Auto-attack (yellow when ready).
    drawIndicator(baseX, player.canAttack(), 220, 200, 60, "AA");

    // Q (bright blue when ready).
    drawIndicator(baseX + size + spacing, player.canCastQ(), 90, 180, 255, "Q");

    // E (green when ready, even brighter green while the Battle Surge
    // buff is actively running - tells the player "the buff is LIVE
    // right now" without adding yet another UI element).
    const bool eReady = player.canCastE();
    Uint8 eR = 80, eG = 220, eB = 100;
    if (player.isBattleSurgeActive())
    {
        eR = 255; eG = 215; eB = 90; // yellow-gold during active surge
    }
    drawIndicator(baseX + (size + spacing) * 2.0f, eReady, eR, eG, eB, "E");
}

// Match-end banner: VICTORY / DEFEAT over color overlay
void HUD::renderMatchEndBanner(SDL_Renderer* renderer, const Game& game) const
{
    const GameState state = game.getGameState();
    if (state != GameState::Victory && state != GameState::Defeat) return;

    const char* text = (state == GameState::Victory) ? "VICTORY!" : "DEFEAT!";

    const int scale = 6; // large fills the centre banner band
    const int textW = BitmapFont::measureText(text, scale);
    const int textH = BitmapFont::kGlyphHeight * scale;

    const float centerX = game.getWindowWidth() * 0.5f;
    const float centerY = game.getWindowHeight() * 0.5f;

    // Text is pure white with a black shadow offset 3px down-right so it
    // pops against both the green and red background bands.
    BitmapFont::drawText(renderer, text,
                         centerX - textW * 0.5f + 3,
                         centerY - textH * 0.5f + 3,
                         scale,
                         0, 0, 0);
    BitmapFont::drawText(renderer, text,
                         centerX - textW * 0.5f,
                         centerY - textH * 0.5f,
                         scale,
                         255, 255, 255);

    // Small "press R" hint below the banner.
    const char* hint = "PRESS R TO RESET";
    const int hintScale = 2;
    const int hintW = BitmapFont::measureText(hint, hintScale);
    BitmapFont::drawText(renderer, hint,
                         centerX - hintW * 0.5f,
                         centerY + textH * 0.5f + 20.0f,
                         hintScale,
                         255, 255, 255);
}

// Paused indicator
void HUD::renderPausedIndicator(SDL_Renderer* renderer, const Game& game) const
{
    if (game.getGameState() != GameState::Paused) return;

    const char* text = "PAUSED";
    const int scale = 4;
    const int textW = BitmapFont::measureText(text, scale);
    const int textH = BitmapFont::kGlyphHeight * scale;

    const float centerX = game.getWindowWidth() * 0.5f;
    const float centerY = game.getWindowHeight() * 0.5f;

    // Dim backdrop to highlight the text without obscuring everything.
    SDL_FRect backdrop{
        centerX - textW * 0.5f - 30.0f,
        centerY - textH * 0.5f - 16.0f,
        static_cast<float>(textW) + 60.0f,
        static_cast<float>(textH) + 32.0f
    };
    SDL_SetRenderDrawColor(renderer, 10, 10, 15, 200);
    SDL_RenderFillRectF(renderer, &backdrop);
    SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
    SDL_RenderDrawRectF(renderer, &backdrop);

    BitmapFont::drawText(renderer, text,
                         centerX - textW * 0.5f,
                         centerY - textH * 0.5f,
                         scale,
                         255, 230, 120);
}
