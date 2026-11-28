#include "image.h"
#include <string.h>

namespace gfx {

void fillRows(IndexStrip& s, int y, int h, uint8_t index) {
    fillRect(s, 0, y, kLogicalW, h, index);
}

void fillRect(IndexStrip& s, int x, int y, int w, int h, uint8_t index) {
    int y1 = y + h, x1 = x + w;
    if (y < s.y0) y = s.y0;
    if (y1 > s.y0 + s.h) y1 = s.y0 + s.h;
    if (x < 0) x = 0;
    if (x1 > kLogicalW) x1 = kLogicalW;
    if (x >= x1) return;
    for (int yy = y; yy < y1; ++yy) memset(s.row(yy) + x, index, x1 - x);
}

void drawSprite(IndexStrip& s, const Image4& img, int frame, int x, int y,
                bool flip, const uint8_t* remap) {
    int sy0 = 0, sy1 = img.h;
    if (y + sy0 < s.y0) sy0 = s.y0 - y;
    if (y + sy1 > s.y0 + s.h) sy1 = s.y0 + s.h - y;
    if (sy0 >= sy1 || x >= kLogicalW || x + img.w <= 0) return;

    int sx0 = x < 0 ? -x : 0;
    int sx1 = (x + img.w > kLogicalW) ? kLogicalW - x : img.w;
    for (int sy = sy0; sy < sy1; ++sy) {
        uint8_t* dst = s.row(y + sy);
        for (int sx = sx0; sx < sx1; ++sx) {
            const int srcX = flip ? (img.w - 1 - sx) : sx;
            uint8_t c = img.pixel(frame, srcX, sy);
            if (c == 0) continue;
            if (remap) c = remap[c];
            dst[x + sx] = c;
        }
    }
}

void drawRepeatingLayer(IndexStrip& s, const Image4& img, int y, int scrollX) {
    int r0 = y < s.y0 ? s.y0 - y : 0;
    int r1 = (y + img.h > s.y0 + s.h) ? s.y0 + s.h - y : img.h;
    if (r0 >= r1) return;
    int start = scrollX % img.w;
    if (start < 0) start += img.w;
    for (int r = r0; r < r1; ++r) {
        uint8_t* dst = s.row(y + r);
        int sx = start;
        for (int x = 0; x < kLogicalW; ++x) {
            const uint8_t c = img.pixel(0, sx, r);
            if (c) dst[x] = c;
            if (++sx == img.w) sx = 0;
        }
    }
}

}  // namespace gfx
