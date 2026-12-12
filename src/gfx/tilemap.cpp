// Hot drawing code: the Arduino build uses -Os; optimise this file for speed.
#if defined(ARDUINO)
#pragma GCC optimize("O2")
#endif
#include "tilemap.h"

namespace gfx {

static int floorDiv(int a, int b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }

void drawTilemap(IndexStrip& s, const Image4& tiles, const TileSource& map, int rows,
                 int cameraX, int worldTopY) {
    const int ts = tiles.w;
    const int firstCol = floorDiv(cameraX, ts);
    const int offsetX = cameraX - firstCol * ts;   // 0..ts-1
    const int cols = kScreenW / ts + 2;

    // Only the tile rows that overlap this strip.
    int r0 = floorDiv(s.y0 - worldTopY, ts);
    int r1 = floorDiv(s.y0 + s.h - 1 - worldTopY, ts);
    if (r0 < 0) r0 = 0;
    if (r1 >= rows) r1 = rows - 1;

    for (int r = r0; r <= r1; ++r) {
        const int y = worldTopY + r * ts;
        for (int c = 0; c < cols; ++c) {
            const uint8_t id = map.tileAt(firstCol + c, r);
            if (id == 0 || id >= tiles.frames) continue;
            drawSprite(s, tiles, id, c * ts - offsetX, y);
        }
    }
}

}  // namespace gfx
