#pragma once
#include <stdint.h>
#include "palette.h"

namespace gfx {

// Byte-swapped RGB565 (the order the panel expects over SPI).
inline uint16_t swap16(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }

struct PanelPalette {
    uint16_t c[kPaletteSize];   // byte-swapped
};
PanelPalette toPanelPalette(const Palette& p);

// Maps `rows` screen rows of 320 strip indices to panel pixels, one to one.
void expandStrip(const uint8_t* idx, int rows, const PanelPalette& pal, uint16_t* out);

}  // namespace gfx
