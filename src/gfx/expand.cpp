// Hot drawing code: the Arduino build uses -Os; optimise this file for speed.
#if defined(ARDUINO)
#pragma GCC optimize("O2")
#endif
#include "expand.h"
#include "screen.h"

namespace gfx {

PanelPalette toPanelPalette(const Palette& p) {
    PanelPalette out;
    for (int i = 0; i < kPaletteSize; ++i) out.c[i] = swap16(p.c[i]);
    return out;
}

void expandStrip(const uint8_t* idx, int rows, const PanelPalette& pal, uint16_t* out) {
    // Two pixels per 32-bit store (little-endian: first pixel in the low half); faster on the device.
    const int n = rows * kScreenW;
    uint32_t* out32 = reinterpret_cast<uint32_t*>(out);
    int i = 0;
    for (; i + 1 < n; i += 2)
        out32[i >> 1] = (uint32_t)pal.c[idx[i]] | ((uint32_t)pal.c[idx[i + 1]] << 16);
    if (i < n) out[i] = pal.c[idx[i]];
}

}  // namespace gfx
