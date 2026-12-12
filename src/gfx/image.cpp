// Hot drawing code: the Arduino build uses -Os; optimise this file for speed.
#if defined(ARDUINO)
#pragma GCC optimize("O2")
#endif
#include "image.h"
#include <string.h>

namespace gfx {

namespace {

// Copies source pixels sx0..sx1-1 of a 4bpp row to out[0..sx1-sx0-1], skipping
// colour 0. Works a byte (two pixels) at a time and skips empty bytes, which
// are common in sprites and background layers (speed on the device).
inline void blitRow4(uint8_t* out, const uint8_t* src, int sx0, int sx1, uint8_t base) {
    int sx = sx0;
    if (sx & 1) {   // odd first pixel: low nibble
        const uint8_t c = src[sx >> 1] & 0x0F;
        if (c) *out = base | c;
        ++sx;
        ++out;
    }
    for (; sx + 1 < sx1; sx += 2, out += 2) {   // whole bytes: two pixels each
        const uint8_t b = src[sx >> 1];
        if (!b) continue;
        const uint8_t hi = b >> 4, lo = b & 0x0F;
        if (hi) out[0] = base | hi;
        if (lo) out[1] = base | lo;
    }
    if (sx < sx1) {   // odd last pixel: high nibble
        const uint8_t c = src[sx >> 1] >> 4;
        if (c) *out = base | c;
    }
}

}  // namespace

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
        uint8_t* dst = s.row(y + sy) + x + sx0;   // screen pixel of source x sx0
        const uint8_t* src = frameData + sy * (w >> 1);
        if (flip) {
            for (int sx = sx0; sx < sx1; ++sx) {
                const int srcX = w - 1 - sx;
                const uint8_t b = src[srcX >> 1];
                const uint8_t c = (srcX & 1) ? (b & 0x0F) : (b >> 4);
                if (c) dst[sx - sx0] = base | c;
            }
            continue;
        }
        blitRow4(dst, src, sx0, sx1, base);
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
        // Straight runs of the source row: from `start` to its end, then from 0 again.
        int x = 0, sx = start;
        while (x < kScreenW) {
            const int n = (w - sx < kScreenW - x) ? w - sx : kScreenW - x;
            blitRow4(dst + x, row, sx, sx + n, base);
            x += n;
            sx = 0;
        }
    }
}

}  // namespace gfx
