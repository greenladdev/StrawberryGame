#pragma once
#include <stdint.h>
#include "image.h"

namespace gfx {

// Supplies tile ids for world columns. Tile id 0 is empty.
class TileSource {
public:
    virtual ~TileSource() = default;
    virtual uint8_t tileAt(int worldCol, int row) const = 0;
};

// Draws the visible part of a tilemap. `tiles` stores one 16x16 tile per frame
// (frame N = tile id N). `cameraX` is the world x at the left screen edge;
// `worldTopY` is the screen y where world row 0 starts.
void drawTilemap(IndexStrip& s, const Image4& tiles, const TileSource& map, int rows,
                 int cameraX, int worldTopY);

}  // namespace gfx
