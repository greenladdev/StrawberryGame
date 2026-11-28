// 4bpp indexed images, a strip-sized index buffer, and drawing primitives.
// Everything here works in logical pixels and is hardware independent.
#pragma once
#include <stdint.h>
#include "screen.h"

namespace gfx {

// 4 bits per pixel, two pixels per byte (high nibble = left pixel). Index 0
// is transparent for sprites. Frames are stored one after another.
struct Image4 {
    uint8_t w, h;
    uint8_t frames;
    const uint8_t* data;

    int frameBytes() const { return (w * h + 1) / 2; }
    uint8_t pixel(int frame, int x, int y) const {
        const int i = y * w + x;
        const uint8_t b = data[frame * frameBytes() + (i >> 1)];
        return (i & 1) ? (b & 0x0F) : (b >> 4);
    }
};

// Index buffer for one horizontal strip of the logical screen.
struct IndexStrip {
    uint8_t px[kLogicalW * kMaxStripRows];
    int y0 = 0;   // logical screen y of the first row
    int h = 0;    // rows in this strip

    bool coversRow(int y) const { return y >= y0 && y < y0 + h; }
    uint8_t* row(int y) { return &px[(y - y0) * kLogicalW]; }
};

void fillRows(IndexStrip& s, int y, int h, uint8_t index);
void fillRect(IndexStrip& s, int x, int y, int w, int h, uint8_t index);

// Draws a sprite frame with index 0 transparent. `flip` mirrors horizontally.
// `remap`, if non-null, maps each source index through a 16-entry table
// (used for flashes and recolours).
void drawSprite(IndexStrip& s, const Image4& img, int frame, int x, int y,
                bool flip = false, const uint8_t* remap = nullptr);

// Draws an opaque, horizontally repeating background image at screen row `y`,
// scrolled left by `scrollX` pixels. Index 0 is transparent here too.
void drawRepeatingLayer(IndexStrip& s, const Image4& img, int y, int scrollX);

// Parallax: how far a layer scrolls for a camera position.
// shift 0 = tilemap (1x), 1 = mid (1/2), 2 = far (1/4).
constexpr int layerScroll(int cameraX, int shift) { return cameraX >> shift; }

}  // namespace gfx
