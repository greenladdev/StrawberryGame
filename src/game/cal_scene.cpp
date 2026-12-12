#include "cal_scene.h"

#include "assets/assets.h"
#include "calibration.h"
#include "sky.h"
#include "widgets.h"

namespace mia {

const gfx::Palette& CalibrationScene::palette() const { return assets::kSettingPalettes[0]; }

void CalibrationScene::drawStrip(gfx::IndexStrip& s) {
    using gfx::TextColour;
    // The garden sky, as in the game, over the whole screen.
    for (int y = s.y0; y < s.y0 + s.h; ++y) skyRow(s.row(y), y, 0, gfx::kScreenH);
    // The card stays clear of the targets (screen y 9-41 and 198-230).
    drawCardPx(s, 40, 62, 240, 116);
    centredText(s, 76, "TOUCH SETUP", kFontHeading, TextColour::Red);
    centredText(s, 104, "TAP THE CENTRE OF EACH TARGET", kFontRegular, TextColour::Red);
    centredText(s, 120, "USE A FINGERNAIL OR STYLUS", kFontRegular, TextColour::Red);
    if (_msg == Message::Thanks) centredText(s, 146, "THANKS!", kFontHeading, TextColour::Red);
    if (_msg == Message::Retry) {   // too wide for one line in the regular font
        centredText(s, 142, "THAT DIDN'T LINE UP -", kFontRegular, TextColour::Red);
        centredText(s, 156, "LET'S TRY AGAIN", kFontRegular, TextColour::Red);
    }
    for (int i = 0; i < 4 && i <= _done; ++i) {   // done targets, then the pending one
        const int x = kCalTargets[i].x * 2 + 1 - 16, y = kCalTargets[i].y * 2 + 1 - 16;
        gfx::drawSprite(s, assets::cal_target, i < _done ? 1 : 0, x, y);
    }
}

}  // namespace mia
