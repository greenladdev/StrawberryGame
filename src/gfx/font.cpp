#include "font.h"
#include "screen.h"

namespace gfx {
namespace {

// Each glyph: 5 rows of 3 bits (bit 2 = left column), packed row 0 first.
#define G(a, b, c, d, e) (uint16_t)(((a) << 12) | ((b) << 9) | ((c) << 6) | ((d) << 3) | (e))

struct Glyph { char ch; uint16_t bits; };

const Glyph kGlyphs[] = {
    {'0', G(7, 5, 5, 5, 7)}, {'1', G(2, 6, 2, 2, 7)}, {'2', G(7, 1, 7, 4, 7)},
    {'3', G(7, 1, 3, 1, 7)}, {'4', G(5, 5, 7, 1, 1)}, {'5', G(7, 4, 7, 1, 7)},
    {'6', G(7, 4, 7, 5, 7)}, {'7', G(7, 1, 2, 2, 2)}, {'8', G(7, 5, 7, 5, 7)},
    {'9', G(7, 5, 7, 1, 7)},
    {'A', G(2, 5, 7, 5, 5)}, {'B', G(6, 5, 6, 5, 6)}, {'C', G(3, 4, 4, 4, 3)},
    {'D', G(6, 5, 5, 5, 6)}, {'E', G(7, 4, 6, 4, 7)}, {'F', G(7, 4, 6, 4, 4)},
    {'G', G(3, 4, 5, 5, 3)}, {'H', G(5, 5, 7, 5, 5)}, {'I', G(7, 2, 2, 2, 7)},
    {'J', G(1, 1, 1, 5, 2)}, {'K', G(5, 5, 6, 5, 5)}, {'L', G(4, 4, 4, 4, 7)},
    {'M', G(5, 7, 7, 5, 5)}, {'N', G(6, 5, 5, 5, 5)}, {'O', G(2, 5, 5, 5, 2)},
    {'P', G(6, 5, 6, 4, 4)}, {'Q', G(2, 5, 5, 6, 3)}, {'R', G(6, 5, 6, 5, 5)},
    {'S', G(3, 4, 2, 1, 6)}, {'T', G(7, 2, 2, 2, 2)}, {'U', G(5, 5, 5, 5, 7)},
    {'V', G(5, 5, 5, 5, 2)}, {'W', G(5, 5, 7, 7, 5)}, {'X', G(5, 5, 2, 5, 5)},
    {'Y', G(5, 5, 2, 2, 2)}, {'Z', G(7, 1, 2, 4, 7)},
    {' ', 0},                {'\'', G(2, 2, 0, 0, 0)}, {'!', G(2, 2, 2, 0, 2)},
    {':', G(0, 2, 0, 2, 0)}, {'.', G(0, 0, 0, 0, 2)}, {',', G(0, 0, 0, 2, 4)},
    {'-', G(0, 0, 7, 0, 0)}, {'+', G(0, 2, 7, 2, 0)}, {'/', G(1, 1, 2, 4, 4)},
    {'?', G(7, 1, 3, 0, 2)}, {'=', G(0, 7, 0, 7, 0)}, {'x', G(0, 5, 2, 5, 0)},
    {'%', G(5, 1, 2, 4, 5)}, {'(', G(1, 2, 2, 2, 1)}, {')', G(4, 2, 2, 2, 4)},
    {'*', G(0, 5, 2, 5, 0)}, {'<', G(1, 2, 4, 2, 1)}, {'>', G(4, 2, 1, 2, 4)},
};
#undef G

uint16_t glyphBits(char ch) {
    if (ch >= 'a' && ch <= 'z' && ch != 'x') ch = (char)(ch - 'a' + 'A');
    for (const Glyph& g : kGlyphs) if (g.ch == ch) return g.bits;
    return 0x7FFF;   // unknown: solid block, easy to spot
}

}  // namespace

int textWidth(const char* text, int scale) {
    int n = 0;
    for (const char* p = text; *p; ++p) ++n;
    return n ? (n * kFontCellW - 1) * scale : 0;
}

int drawText(IndexStrip& s, int x, int y, const char* text, uint8_t colour, int scale) {
    for (const char* p = text; *p; ++p) {
        const uint16_t bits = glyphBits(*p);
        if (bits) {
            for (int r = 0; r < 5; ++r) {
                for (int c = 0; c < 3; ++c) {
                    if (bits & (1u << (14 - (r * 3 + c)))) {
                        fillRect(s, x + c * scale, y + r * scale, scale, scale, colour);
                    }
                }
            }
        }
        x += kFontCellW * scale;
    }
    return x;
}

int drawTextShadow(IndexStrip& s, int x, int y, const char* text, uint8_t colour,
                   uint8_t shadow, int scale) {
    drawText(s, x + kScale, y + kScale, text, shadow, scale);
    return drawText(s, x, y, text, colour, scale);
}

}  // namespace gfx
