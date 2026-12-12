#include "image.h"
#include <string.h>

namespace gfx {

void fillRows(IndexStrip& s, int y, int h, uint8_t index) {
    fillRect(s, 0, y, kScreenW, h, index);
}

void fillRect(IndexStrip& s, int x, int y, int w, int h, uint8_t index) {
    int y1 = y + h, x1 = x + w;
    if (y < s.y0) y = s.y0;
    if (y1 > s.y0 + s.h) y1 = s.y0 + s.h;
    if (x < 0) x = 0;
    if (x1 > kScreenW) x1 = kScreenW;
    if (x >= x1) return;
    for (int yy = y; yy < y1; ++yy) memset(s.row(yy) + x, index, x1 - x);
}

void drawSprite(IndexStrip& s, const Image4& img, int frame, int x, int y, bool flip) {
    int sy0 = 0, sy1 = img.h;
    if (y + sy0 < s.y0) sy0 = s.y0 - y;
    if (y + sy1 > s.y0 + s.h) sy1 = s.y0 + s.h - y;
    if (sy0 >= sy1 || x >= kScreenW || x + img.w <= 0) return;

    // Row pointers and locals (not Image4::pixel) keep these loops fast on the device.
    const uint8_t base = (uint8_t)(img.bank << 4);
    const int w = img.w;
    const int sx0 = x < 0 ? -x : 0;
    const int sx1 = (x + w > kScreenW) ? kScreenW - x : w;
    const uint8_t* frameData = img.data + frame * img.frameBytes();
    for (int sy = sy0; sy < sy1; ++sy) {
        uint8_t* dst = s.row(y + sy) + x;
        const uint8_t* src = frameData + sy * (w >> 1);
        if (flip) {
            for (int sx = sx0; sx < sx1; ++sx) {
                const int srcX = w - 1 - sx;
                const uint8_t b = src[srcX >> 1];
                const uint8_t c = (srcX & 1) ? (b & 0x0F) : (b >> 4);
                if (c) dst[sx] = base | c;
            }
            continue;
        }
        int sx = sx0;
        if (sx & 1) {   // odd first pixel: low nibble
            const uint8_t c = src[sx >> 1] & 0x0F;
            if (c) dst[sx] = base | c;
            ++sx;
        }
        for (; sx + 1 < sx1; sx += 2) {   // whole bytes: two pixels each
            const uint8_t b = src[sx >> 1];
            const uint8_t hi = b >> 4, lo = b & 0x0F;
            if (hi) dst[sx] = base | hi;
            if (lo) dst[sx + 1] = base | lo;
        }
        if (sx < sx1) {   // odd last pixel: high nibble
            const uint8_t c = src[sx >> 1] >> 4;
            if (c) dst[sx] = base | c;
        }
    }
}

void drawRepeatingLayer(IndexStrip& s, const Image4& img, int y, int scrollX) {
    const int r0 = y < s.y0 ? s.y0 - y : 0;
    const int r1 = (y + img.h > s.y0 + s.h) ? s.y0 + s.h - y : img.h;
    if (r0 >= r1) return;
    // Row pointer and locals (not Image4::pixel) keep this loop fast on the device.
    const uint8_t base = (uint8_t)(img.bank << 4);
    const int w = img.w;
    int start = scrollX % w;
    if (start < 0) start += w;
    for (int r = r0; r < r1; ++r) {
        uint8_t* dst = s.row(y + r);
        const uint8_t* row = img.data + r * (w >> 1);
        int sx = start;
        for (int x = 0; x < kScreenW; ++x) {
            const uint8_t b = row[sx >> 1];
            const uint8_t c = (sx & 1) ? (b & 0x0F) : (b >> 4);
            if (c) dst[x] = base | c;
            if (++sx == w) sx = 0;
        }
    }
}

}  // namespace gfx
