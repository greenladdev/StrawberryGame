#include "expand.h"
#include "screen.h"

namespace gfx {

PanelPalette toPanelPalette(const Palette& p) {
    PanelPalette out;
    for (int i = 0; i < kPaletteSize; ++i) out.c[i] = swap16(p.c[i]);
    return out;
}

void expandStrip(const uint8_t* idx, int rows, const PanelPalette& pal, uint16_t* out) {
    const int n = rows * kScreenW;
    for (int i = 0; i < n; ++i) out[i] = pal.c[idx[i]];
}

}  // namespace gfx
