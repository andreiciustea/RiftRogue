#include "systems/BitmapFont.h"

#include <array>
#include <cctype>

namespace
{
    // Each glyph is 7 bytes, one per row. The low 5 bits of each byte
    // hold the pixel pattern (bit 4 = leftmost, bit 0 = rightmost).
    //
    // 'A' for example:
    //   0b01110   .XXX.
    //   0b10001   X...X
    //   0b10001   X...X
    //   0b11111   XXXXX
    //   0b10001   X...X
    //   0b10001   X...X
    //   0b10001   X...X
    using Glyph = std::array<uint8_t, 7>;

    constexpr Glyph kGlyph_0 = { 0b01110, 0b10001, 0b10011, 0b10101, 0b11001, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_1 = { 0b00100, 0b01100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 };
    constexpr Glyph kGlyph_2 = { 0b01110, 0b10001, 0b00001, 0b00010, 0b00100, 0b01000, 0b11111 };
    constexpr Glyph kGlyph_3 = { 0b11110, 0b00001, 0b00001, 0b01110, 0b00001, 0b00001, 0b11110 };
    constexpr Glyph kGlyph_4 = { 0b00010, 0b00110, 0b01010, 0b10010, 0b11111, 0b00010, 0b00010 };
    constexpr Glyph kGlyph_5 = { 0b11111, 0b10000, 0b11110, 0b00001, 0b00001, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_6 = { 0b00110, 0b01000, 0b10000, 0b11110, 0b10001, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_7 = { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b01000, 0b01000 };
    constexpr Glyph kGlyph_8 = { 0b01110, 0b10001, 0b10001, 0b01110, 0b10001, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_9 = { 0b01110, 0b10001, 0b10001, 0b01111, 0b00001, 0b00010, 0b01100 };

    constexpr Glyph kGlyph_A = { 0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 };
    constexpr Glyph kGlyph_B = { 0b11110, 0b10001, 0b10001, 0b11110, 0b10001, 0b10001, 0b11110 };
    constexpr Glyph kGlyph_C = { 0b01110, 0b10001, 0b10000, 0b10000, 0b10000, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_D = { 0b11110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b11110 };
    constexpr Glyph kGlyph_E = { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111 };
    constexpr Glyph kGlyph_F = { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b10000 };
    constexpr Glyph kGlyph_G = { 0b01110, 0b10001, 0b10000, 0b10111, 0b10001, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_H = { 0b10001, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001 };
    constexpr Glyph kGlyph_I = { 0b01110, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b01110 };
    constexpr Glyph kGlyph_J = { 0b00111, 0b00010, 0b00010, 0b00010, 0b00010, 0b10010, 0b01100 };
    constexpr Glyph kGlyph_K = { 0b10001, 0b10010, 0b10100, 0b11000, 0b10100, 0b10010, 0b10001 };
    constexpr Glyph kGlyph_L = { 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b10000, 0b11111 };
    constexpr Glyph kGlyph_M = { 0b10001, 0b11011, 0b10101, 0b10101, 0b10001, 0b10001, 0b10001 };
    constexpr Glyph kGlyph_N = { 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001, 0b10001 };
    constexpr Glyph kGlyph_O = { 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_P = { 0b11110, 0b10001, 0b10001, 0b11110, 0b10000, 0b10000, 0b10000 };
    constexpr Glyph kGlyph_Q = { 0b01110, 0b10001, 0b10001, 0b10001, 0b10101, 0b10010, 0b01101 };
    constexpr Glyph kGlyph_R = { 0b11110, 0b10001, 0b10001, 0b11110, 0b10100, 0b10010, 0b10001 };
    constexpr Glyph kGlyph_S = { 0b01110, 0b10001, 0b10000, 0b01110, 0b00001, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_T = { 0b11111, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00100 };
    constexpr Glyph kGlyph_U = { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 };
    constexpr Glyph kGlyph_V = { 0b10001, 0b10001, 0b10001, 0b10001, 0b10001, 0b01010, 0b00100 };
    constexpr Glyph kGlyph_W = { 0b10001, 0b10001, 0b10001, 0b10101, 0b10101, 0b11011, 0b10001 };
    constexpr Glyph kGlyph_X = { 0b10001, 0b10001, 0b01010, 0b00100, 0b01010, 0b10001, 0b10001 };
    constexpr Glyph kGlyph_Y = { 0b10001, 0b10001, 0b01010, 0b00100, 0b00100, 0b00100, 0b00100 };
    constexpr Glyph kGlyph_Z = { 0b11111, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111 };

    constexpr Glyph kGlyph_COLON  = { 0b00000, 0b00100, 0b00100, 0b00000, 0b00100, 0b00100, 0b00000 };
    constexpr Glyph kGlyph_SLASH  = { 0b00001, 0b00010, 0b00010, 0b00100, 0b01000, 0b01000, 0b10000 };
    constexpr Glyph kGlyph_DASH   = { 0b00000, 0b00000, 0b00000, 0b11110, 0b00000, 0b00000, 0b00000 };
    constexpr Glyph kGlyph_PERIOD = { 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b01100, 0b01100 };
    constexpr Glyph kGlyph_EXCLAM = { 0b00100, 0b00100, 0b00100, 0b00100, 0b00100, 0b00000, 0b00100 };
    constexpr Glyph kGlyph_SPACE  = { 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000 };
    constexpr Glyph kGlyph_UNKNOWN= { 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111 };

    const Glyph& glyphFor(char c)
    {
        // Uppercase ASCII letters and digits.
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');

        switch (c)
        {
        case '0': return kGlyph_0; case '1': return kGlyph_1;
        case '2': return kGlyph_2; case '3': return kGlyph_3;
        case '4': return kGlyph_4; case '5': return kGlyph_5;
        case '6': return kGlyph_6; case '7': return kGlyph_7;
        case '8': return kGlyph_8; case '9': return kGlyph_9;

        case 'A': return kGlyph_A; case 'B': return kGlyph_B;
        case 'C': return kGlyph_C; case 'D': return kGlyph_D;
        case 'E': return kGlyph_E; case 'F': return kGlyph_F;
        case 'G': return kGlyph_G; case 'H': return kGlyph_H;
        case 'I': return kGlyph_I; case 'J': return kGlyph_J;
        case 'K': return kGlyph_K; case 'L': return kGlyph_L;
        case 'M': return kGlyph_M; case 'N': return kGlyph_N;
        case 'O': return kGlyph_O; case 'P': return kGlyph_P;
        case 'Q': return kGlyph_Q; case 'R': return kGlyph_R;
        case 'S': return kGlyph_S; case 'T': return kGlyph_T;
        case 'U': return kGlyph_U; case 'V': return kGlyph_V;
        case 'W': return kGlyph_W; case 'X': return kGlyph_X;
        case 'Y': return kGlyph_Y; case 'Z': return kGlyph_Z;

        case ':': return kGlyph_COLON;
        case '/': return kGlyph_SLASH;
        case '-': return kGlyph_DASH;
        case '.': return kGlyph_PERIOD;
        case '!': return kGlyph_EXCLAM;
        case ' ': return kGlyph_SPACE;

        default: return kGlyph_UNKNOWN;
        }
    }
}

namespace BitmapFont
{
    int drawText(SDL_Renderer* renderer,
                 const std::string& text,
                 float x, float y,
                 int scale,
                 Uint8 r, Uint8 g, Uint8 b, Uint8 a)
    {
        if (renderer == nullptr || scale <= 0) return 0;

        SDL_SetRenderDrawColor(renderer, r, g, b, a);

        float cursorX = x;
        const float pixelSize = static_cast<float>(scale);

        for (char c : text)
        {
            const Glyph& glyph = glyphFor(c);

            // Walk the 5x7 grid, filling a scalexscale rect per lit bit.
            for (int row = 0; row < kGlyphHeight; ++row)
            {
                const uint8_t bits = glyph[row];
                for (int col = 0; col < kGlyphWidth; ++col)
                {
                    // Bit at position (kGlyphWidth-1-col) is leftmost when col=0.
                    const uint8_t mask = static_cast<uint8_t>(1u << (kGlyphWidth - 1 - col));
                    if (bits & mask)
                    {
                        SDL_FRect pixel{
                            cursorX + col * pixelSize,
                            y      + row * pixelSize,
                            pixelSize,
                            pixelSize
                        };
                        SDL_RenderFillRectF(renderer, &pixel);
                    }
                }
            }

            cursorX += kGlyphAdvance * pixelSize;
        }

        return static_cast<int>(cursorX - x);
    }

    int measureText(const std::string& text, int scale)
    {
        if (scale <= 0) return 0;
        return static_cast<int>(text.size()) * kGlyphAdvance * scale;
    }
}
