// Proportional bitmap fonts drawn from a 4bpp glyph sheet (one glyph per
// frame, left-aligned in its cell). Glyphs are painted with fill colours 1-3;
// TextColour shifts those to 4-6 (gold) or 7-9 (red). Other colours (the
// outline) are drawn unchanged. Lower-case letters draw as upper case;
// characters missing from the font are skipped. Coordinates are screen px.
#pragma once
#include <stdint.h>
#include "image.h"

namespace gfx {

struct Font {
    const Image4* sheet;
    const char* chars;       // the character in each frame, in order
    const uint8_t* widths;   // advance width of each frame, without spacing
    int spacing;             // px between glyphs
    int spaceWidth;          // advance for ' '
};

enum class TextColour : uint8_t { White = 0, Gold = 3, Red = 6 };

int textWidth(const char* text, const Font& f);
// Draws text with its top-left corner at (x, y). Returns the x after the text,
// or x itself if the text misses the strip.
int drawText(IndexStrip& s, int x, int y, const char* text, const Font& f, TextColour c);

}  // namespace gfx
