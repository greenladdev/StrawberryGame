// 4bpp images tagged with a palette bank, a screen-width 8-bit index strip,
// and drawing primitives. Coordinates are screen pixels (320x240).
#pragma once
#include <stdint.h>
#include "palette.h"
#include "screen.h"

namespace gfx {

// 4 bits per pixel, two pixels per byte (high nibble = left pixel). Colour 0
// is transparent. Frames are stored one after another. Pixels are drawn as
// bank * 16 + colour.
struct Image4 {
    uint16_t w, h;
    uint8_t frames;
    uint8_t bank;
    const uint8_t* data;

    int frameBytes() const { return (w * h + 1) / 2; }
    uint8_t pixel(int frame, int x, int y) const {
        const int i = y * w + x;
        const uint8_t b = data[frame * frameBytes() + (i >> 1)];
        return (i & 1) ? (b & 0x0F) : (b >> 4);
    }
};

// Index buffer for one horizontal strip of the screen: one byte per pixel,
// bank * 16 + colour.
struct IndexStrip {
    alignas(4) uint8_t px[kScreenW * kMaxStripRows];   // rows are word-aligned (320 bytes)
    int y0 = 0;   // screen y of the first row
    int h = 0;    // rows in this strip

    bool coversRow(int y) const { return y >= y0 && y < y0 + h; }
    uint8_t* row(int y) { return &px[(y - y0) * kScreenW]; }
};

// `index` is a full strip index (bank * 16 + colour).
void fillRows(IndexStrip& s, int y, int h, uint8_t index);
void fillRect(IndexStrip& s, int x, int y, int w, int h, uint8_t index);

// Draws a sprite frame; colour 0 is transparent. `flip` mirrors horizontally.
void drawSprite(IndexStrip& s, const Image4& img, int frame, int x, int y, bool flip = false);

// Draws a horizontally repeating background image at screen row `y`,
// scrolled left by `scrollX` pixels. Colour 0 is transparent.
void drawRepeatingLayer(IndexStrip& s, const Image4& img, int y, int scrollX);

// Parallax: how far a layer scrolls for a camera position.
// shift 0 = tilemap (1x), 1 = 1/2, 2 = 1/4, 3 = 1/8, 4 = 1/16.
constexpr int layerScroll(int cameraX, int shift) { return cameraX >> shift; }

}  // namespace gfx
