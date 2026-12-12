// Screen layout. Gameplay uses a 160x120 logical grid; everything is drawn on
// the native 320x240 panel grid ("screen pixels"), 2 screen px per logical px.
#pragma once
#include <stdint.h>

namespace gfx {

constexpr int kLogicalW = 160;
constexpr int kLogicalH = 120;
constexpr int kScale = 2;                      // screen px per logical px
constexpr int kScreenW = kLogicalW * kScale;   // 320
constexpr int kScreenH = kLogicalH * kScale;   // 240
constexpr int kPanelW = kScreenW;
constexpr int kPanelH = kScreenH;

// Top HUD band (redrawn only when dirty) and the scrolling playfield below it,
// in screen rows.
constexpr int kHudH = 16 * kScale;                    // 32
constexpr int kPlayfieldY = kHudH;
constexpr int kPlayfieldH = kScreenH - kHudH;         // 208

// Playfield strips: 8 x 26 rows. The HUD band is its own strip.
constexpr int kStripRows = 13 * kScale;               // 26
constexpr int kPlayfieldStrips = kPlayfieldH / kStripRows;   // 8
static_assert(kPlayfieldStrips * kStripRows == kPlayfieldH, "strips must tile playfield");
constexpr int kMaxStripRows = (kHudH > kStripRows) ? kHudH : kStripRows;   // 32

}  // namespace gfx
