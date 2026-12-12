// Tiny 3x5 pixel font on a 4x6 cell. Upper case, digits and a little
// punctuation; lower-case letters are drawn as upper case.
#pragma once
#include <stdint.h>
#include "image.h"

namespace gfx {

constexpr int kFontCellW = 4;
constexpr int kFontCellH = 6;

int textWidth(const char* text, int scale = 1);
// Draws text with its top-left corner at (x, y). Returns the x after the text.
int drawText(IndexStrip& s, int x, int y, const char* text, uint8_t colour, int scale = 1);
// Draws text with a drop shadow in `shadow` (drawn first), offset by one
// logical pixel (kScale screen pixels) at any scale.
int drawTextShadow(IndexStrip& s, int x, int y, const char* text, uint8_t colour,
                   uint8_t shadow, int scale = 1);

}  // namespace gfx
