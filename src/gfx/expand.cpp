#include "expand.h"
#include <string.h>
#include "screen.h"

namespace gfx {

PanelPalette toPanelPalette(const Palette& p) {
    PanelPalette out;
    for (int i = 0; i < kPaletteSize; ++i) out.c[i] = swap16(p.c[i]);
    return out;
}

void expandStrip(const uint8_t* idx, int rows, const PanelPalette& pal, uint16_t* out) {
    // Pre-doubled 32-bit colours: two identical panel pixels per write.
    uint32_t dbl[kPaletteSize];
    for (int i = 0; i < kPaletteSize; ++i) dbl[i] = (uint32_t)pal.c[i] * 0x00010001u;

    for (int r = 0; r < rows; ++r) {
        const uint8_t* src = idx + r * kLogicalW;
        uint32_t* row0 = reinterpret_cast<uint32_t*>(out + (2 * r) * kPanelW);
        for (int x = 0; x < kLogicalW; ++x) row0[x] = dbl[src[x] & 0x0F];
        memcpy(out + (2 * r + 1) * kPanelW, row0, kPanelW * sizeof(uint16_t));
    }
}

}  // namespace gfx
