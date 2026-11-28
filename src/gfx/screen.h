// Logical screen layout. All game drawing uses a 160x120 logical grid that is
// shown at 2x on the 320x240 panel.
#pragma once
#include <stdint.h>

namespace gfx {

constexpr int kLogicalW = 160;
constexpr int kLogicalH = 120;
constexpr int kScale = 2;
constexpr int kPanelW = kLogicalW * kScale;   // 320
constexpr int kPanelH = kLogicalH * kScale;   // 240

// Top HUD band (redrawn only when dirty) and the scrolling playfield below it.
constexpr int kHudH = 16;
constexpr int kPlayfieldY = kHudH;
constexpr int kPlayfieldH = kLogicalH - kHudH;        // 104

// Playfield strips: 8 x 13 rows. The HUD band is its own strip.
constexpr int kStripRows = 13;
constexpr int kPlayfieldStrips = kPlayfieldH / kStripRows;   // 8
static_assert(kPlayfieldStrips * kStripRows == kPlayfieldH, "strips must tile playfield");
constexpr int kMaxStripRows = (kHudH > kStripRows) ? kHudH : kStripRows;   // 16

constexpr int kTileSize = 16;

}  // namespace gfx
