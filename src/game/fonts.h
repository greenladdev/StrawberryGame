// fonts.h — the game's two fonts, bound to the generated glyph sheets.
#pragma once
#include "gfx/font.h"

namespace mia {
extern const gfx::Font kFontRegular;   // ~9 px tall: HUD, buttons, body text
extern const gfx::Font kFontHeading;   // ~16 px tall: PAUSED, GAME OVER, big score
}  // namespace mia
