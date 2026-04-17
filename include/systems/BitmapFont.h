#ifndef RIFTROGUE_BITMAPFONT_H
#define RIFTROGUE_BITMAPFONT_H

#include <SDL.h>
#include <string>

// Tiny 5x7 bitmap font. Glyphs are drawn as small filled rectangles,
// one per lit pixel. Supports digits, upper-case A-Z, and a handful of
// punctuation (`: / - . ! ` and space). Lower-case input is upcased
// before rendering; unknown characters render as a solid block.
//
// Text is drawn at an integer `scale` so the HUD can pick a readable
// size: scale=2 gives 10x14 glyphs, scale=3 gives 15x21.
namespace BitmapFont
{
    constexpr int kGlyphWidth   = 5;
    constexpr int kGlyphHeight  = 7;
    constexpr int kGlyphAdvance = kGlyphWidth + 1; // one column gap

    // Draw a single-line string at (x, y). Returns the pixel width
    // drawn so the caller can chain text placement.
    int drawText(SDL_Renderer* renderer,
                 const std::string& text,
                 float x, float y,
                 int scale,
                 Uint8 r, Uint8 g, Uint8 b, Uint8 a = 255);

    // Width of a string without drawing - used for centring and
    // right-alignment.
    int measureText(const std::string& text, int scale);
}

#endif
