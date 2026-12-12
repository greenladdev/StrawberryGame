// Hot drawing code: the Arduino build uses -Os; optimise this file for speed.
#if defined(ARDUINO)
#pragma GCC optimize("O2")
#endif
#include "sky.h"

#include <string.h>

#include "gfx/palette.h"
#include "gfx/screen.h"

namespace mia {
namespace {
constexpr uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
}  // namespace

void skyRow(uint8_t* row, int y, int top, int rows) {
    if (y < top) {
        memset(row, gfx::bankIndex(6, 1), gfx::kScreenW);
        return;
    }
    // 4x4 ordered dithering between the 8 bands.
    const int f16 = (y - top) * 7 * 16 / (rows - 1);
    const int b = f16 >> 4, t = f16 & 15;
    if (t == 0) {
        memset(row, gfx::bankIndex(6, 1 + (b < 7 ? b : 7)), gfx::kScreenW);
        return;
    }
    // The pattern repeats every 4 px: build it once and store it as words (speed on the device).
    uint8_t q[4];
    for (int x = 0; x < 4; ++x) {
        const int c = b + (t > kBayer[y & 3][x] ? 1 : 0);
        q[x] = gfx::bankIndex(6, 1 + (c < 7 ? c : 7));
    }
    uint32_t w;
    memcpy(&w, q, 4);
    for (int i = 0; i < gfx::kScreenW; i += 4) memcpy(row + i, &w, 4);
}

}  // namespace mia
