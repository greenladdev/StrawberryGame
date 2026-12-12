// Hot drawing code: the Arduino build uses -Os; optimise this file for speed.
#if defined(ARDUINO)
#pragma GCC optimize("O2")
#endif
#include "scene.h"

#include <stdio.h>
#include <string.h>

#include "assets/assets.h"
#include "fonts.h"
#include "gfx/tilemap.h"
#include "ui.h"

namespace mia {
namespace {

using gfx::IndexStrip;

// Bank-0 palette indices (see assets_src/README.md).
constexpr uint8_t kRed = 8, kDarkRed = 9, kWhite = 11, kOutline = 15;

// The art must match the gameplay sizes (png2c emits the image sizes). A
// repainted sheet with the wrong size or frame count fails here, not on screen.
static_assert(assets::tiles_w == TILE * gfx::kScale && assets::tiles_h == assets::tiles_w,
              "tiles.png frames must be square, 2x the gameplay tile size");
static_assert(assets::mia_w == MIA_W * gfx::kScale && assets::mia_h == MIA_H * gfx::kScale,
              "mia.png frames must be 2x Mia's gameplay size");
static_assert(assets::mia_frames == kMiaHurt + 1, "mia.png must have every frame in anim.h");

// Logical layout.
constexpr int kPlayfieldYL = gfx::kPlayfieldY / gfx::kScale;   // 16
constexpr int kWorldTopY = kPlayfieldYL - 8;                   // logical y of world y 0

// Background layers (screen px): y position and parallax shift.
constexpr int kCloudsY = gfx::kPlayfieldY + 8, kCloudsShift = 4;
constexpr int kFarHillsY = 88, kFarHillsShift = 3;
constexpr int kNearHillsY = 112, kNearHillsShift = 2;
constexpr int kHedgeY = 140, kHedgeShift = 1;

// Sky: bank-6 gradient, colours 1 (top) .. 8 (horizon) over the playfield's
// 208 rows, with 4x4 ordered dithering between bands.
constexpr int kSkyRows = gfx::kScreenH - gfx::kPlayfieldY;   // 208
constexpr uint8_t kBayer[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

void skyRow(uint8_t* row, int y) {
    if (y < gfx::kPlayfieldY) {   // title screen only
        memset(row, gfx::bankIndex(6, 1), gfx::kScreenW);
        return;
    }
    const int f16 = (y - gfx::kPlayfieldY) * 7 * 16 / (kSkyRows - 1);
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
    uint32_t* out = reinterpret_cast<uint32_t*>(row);
    for (int i = 0; i < gfx::kScreenW / 4; ++i) out[i] = w;
}

// Logical -> screen pixels.
constexpr int S(int v) { return v * gfx::kScale; }

void rectL(IndexStrip& s, int x, int y, int w, int h, uint8_t c) {
    gfx::fillRect(s, S(x), S(y), S(w), S(h), c);
}
void spriteL(IndexStrip& s, const gfx::Image4& img, int frame, int x, int y) {
    gfx::drawSprite(s, img, frame, S(x), S(y));
}
using gfx::TextColour;
// Text at logical (x, y), drawn in screen px.
void textL(IndexStrip& s, int x, int y, const char* t, const gfx::Font& f, TextColour c) {
    gfx::drawText(s, S(x), S(y), t, f, c);
}
// Text centred horizontally on the screen at screen row y.
void centred(IndexStrip& s, int y, const char* t, const gfx::Font& f, TextColour c) {
    gfx::drawText(s, (gfx::kScreenW - gfx::textWidth(t, f)) / 2, y, t, f, c);
}

class LevelTiles : public gfx::TileSource {
public:
    explicit LevelTiles(const Level& l) : _l(l) {}
    uint8_t tileAt(int col, int row) const override { return _l.tile(col, row); }
private:
    const Level& _l;
};

}  // namespace

void GameScene::prepare() {
    const GameState st = _g.state();
    const bool play = st == GameState::Playing || st == GameState::Paused || st == GameState::GameOver;
    if (!play) {
        _hudDirty = true;   // title / calibration draw world art in the HUD band
    } else {
        _hudDirty = st != _lastState || _g.score().total() != _lastScore ||
                    _g.lives() != _lastLives || _g.score().metres() != _lastMetres ||
                    _g.paletteFading();
    }
    _lastState = st;
    _lastScore = _g.score().total();
    _lastLives = _g.lives();
    _lastMetres = _g.score().metres();
}

void GameScene::drawStrip(IndexStrip& s) {
    const GameState st = _g.state();
    switch (st) {
    case GameState::Calibrate:
        gfx::fillRows(s, s.y0, s.h, kOutline);   // the calibration screen draws itself
        return;
    case GameState::Title:
        drawWorld(s, false);
        drawTitle(s);
        return;
    default:
        if (s.y0 < gfx::kHudH) {
            drawHud(s);
            return;
        }
        drawWorld(s, true);
        if (st == GameState::Playing && _g.firstRun() && _g.score().metres() < 120) drawSlideHint(s);
        if (st == GameState::Paused) drawPause(s);
        if (st == GameState::GameOver) drawGameOver(s);
        return;
    }
}

void GameScene::drawWorld(IndexStrip& s, bool clipHud) {
    (void)clipHud;
    const int camS = _g.cameraScreenX();   // camera in screen px (half-step scrolling)

    // Back to front: sky, clouds, far hills, near hills, hedge.
    for (int y = s.y0; y < s.y0 + s.h; ++y) skyRow(s.row(y), y);
    gfx::drawRepeatingLayer(s, assets::clouds, kCloudsY, gfx::layerScroll(camS, kCloudsShift));
    gfx::drawRepeatingLayer(s, assets::far_hills, kFarHillsY, gfx::layerScroll(camS, kFarHillsShift));
    gfx::drawRepeatingLayer(s, assets::near_hills, kNearHillsY, gfx::layerScroll(camS, kNearHillsShift));
    gfx::drawRepeatingLayer(s, assets::hedge, kHedgeY, gfx::layerScroll(camS, kHedgeShift));

    LevelTiles tiles(_g.level());
    gfx::drawTilemap(s, assets::tiles, tiles, WORLD_ROWS, camS, S(kWorldTopY));

    // Entities (positions in logical px, drawn in screen px).
    const EntityPool& pool = _g.entities();
    for (int i = 0; i < EntityPool::kSize; ++i) {
        const Entity& e = pool[i];
        if (!e.active()) continue;
        const int x = S(e.x) - camS, y = S(e.y + kWorldTopY);
        switch (e.type) {
        case EntityType::Seed: gfx::drawSprite(s, assets::seed, 0, x, y); break;
        case EntityType::Strawberry:
            gfx::drawSprite(s, assets::strawberry, 0, x, y + S(((_g.tick() + e.col * 5) >> 3) & 1));
            break;
        case EntityType::Golden:
            gfx::drawSprite(s, assets::golden, 0, x, y + S(((_g.tick() + e.col * 5) >> 3) & 1));
            break;
        case EntityType::Slug: gfx::drawSprite(s, assets::slug, (e.age >> 3) & 1, x, y); break;
        case EntityType::Bird:
            gfx::drawSprite(s, assets::bird, (_g.tick() / 5) & 1, x, y + S(birdBob(_g.tick())));
            break;
        case EntityType::Bramble: gfx::drawSprite(s, assets::bramble, 0, x, y); break;
        case EntityType::Puddle: gfx::drawSprite(s, assets::puddle, 0, x, y); break;
        case EntityType::Vine: {
            // Tip (frame 1) with stem segments (frame 0) stacked up off the top.
            const int sway = S(((_g.tick() + e.col * 7) >> 4) & 1);
            const int seg = assets::vine.h;
            gfx::drawSprite(s, assets::vine, 1, x + sway, y);
            for (int sy = y - seg; sy > gfx::kPlayfieldY - seg; sy -= seg)
                gfx::drawSprite(s, assets::vine, 0, x, sy);
            break;
        }
        case EntityType::Beetle:
            gfx::drawSprite(s, assets::beetle, e.moveT >= 0 ? (e.age >> 2) & 1 : 0, x, y);
            break;
        case EntityType::Bee: gfx::drawSprite(s, assets::bee, (_g.tick() >> 1) & 1, x, y); break;
        case EntityType::Dragonfly:
            gfx::drawSprite(s, assets::dragonfly, (_g.tick() >> 1) & 1, x, y);
            break;
        case EntityType::Sparkle: {
            const int f = e.age / 3;
            if (f < assets::sparkle.frames) gfx::drawSprite(s, assets::sparkle, f, x, y);
            break;
        }
        default: break;
        }
    }

    // Mia.
    if (_g.miaVisible()) {
        spriteL(s, assets::mia, _g.miaFrame(), MIA_SCREEN_X, _g.player().top() + kWorldTopY);
    }
}

void GameScene::drawHud(IndexStrip& s) {
    gfx::fillRows(s, s.y0, s.h, kOutline);
    char buf[16];
    snprintf(buf, sizeof buf, "%lu", (unsigned long)_g.score().total());
    textL(s, 3, 5, buf, kFontRegular, TextColour::White);
    for (int i = 0; i < kStartLives; ++i) {
        if (i < _g.lives()) spriteL(s, assets::heart, 0, 48 + i * 9, 4);
        else rectL(s, 50 + i * 9, 7, 4, 2, kDarkRed);   // empty heart slot
    }
    snprintf(buf, sizeof buf, "%dM", _g.score().metres());
    textL(s, 92, 5, buf, kFontRegular, TextColour::Gold);
    if (_g.state() == GameState::Playing) spriteL(s, assets::pause_icon, 0, 148, 4);
}

void GameScene::drawButton(IndexStrip& s, const Rect& r, const char* label) {
    rectL(s, r.x, r.y, r.w, r.h, kOutline);
    rectL(s, r.x + 1, r.y + 1, r.w - 2, r.h - 2, kRed);
    rectL(s, r.x + 1, r.y + r.h - 3, r.w - 2, 2, kDarkRed);   // bevel
    const int tx = S(r.x) + (S(r.w) - gfx::textWidth(label, kFontRegular)) / 2;
    const int ty = S(r.y) + (S(r.h) - kFontRegular.sheet->h) / 2;
    gfx::drawText(s, tx, ty, label, kFontRegular, TextColour::White);
}

void GameScene::drawPanel(IndexStrip& s, int x, int y, int w, int h) {
    rectL(s, x, y, w, h, kOutline);
    rectL(s, x + 1, y + 1, w - 2, h - 2, kWhite);
    rectL(s, x + 2, y + 2, w - 4, h - 4, kOutline);
}

void GameScene::drawTitle(IndexStrip& s) {
    spriteL(s, assets::logo_berry, 0, 30, 6);
    spriteL(s, assets::logo_berry, 0, 114, 6);
    centred(s, 12, "MIA'S", kFontHeading, TextColour::Red);
    centred(s, 50, "STRAWBERRY ADVENTURE", kFontRegular, TextColour::White);
    char buf[24];
    snprintf(buf, sizeof buf, "BEST %lu", (unsigned long)_g.highScore());
    centred(s, 70, buf, kFontRegular, TextColour::Gold);
    drawButton(s, kStartButton, "START");
    drawButton(s, kMuteButton, _g.muted() ? "MUTE" : "SND");
    centred(s, 204, "TAP = JUMP", kFontRegular, TextColour::White);
    centred(s, 220, "HOLD BOTTOM-LEFT = SLIDE", kFontRegular, TextColour::White);
}

void GameScene::drawSlideHint(IndexStrip& s) {
    // Faint dotted outline of the slide zone during the first run.
    const Rect& z = kSlideZone;
    for (int x = z.x; x < z.x + z.w; x += 4) {
        rectL(s, x, z.y, 1, 1, kWhite);
        rectL(s, x, z.y + z.h - 1, 1, 1, kWhite);
    }
    for (int y = z.y; y < z.y + z.h; y += 4) rectL(s, z.x + z.w - 1, y, 1, 1, kWhite);
    textL(s, 22, z.y + 4, "SLIDE", kFontRegular, TextColour::White);
}

void GameScene::drawPause(IndexStrip& s) {
    drawPanel(s, 40, 34, 80, 50);
    centred(s, 80, "PAUSED", kFontHeading, TextColour::White);
    drawButton(s, kResumeButton, "RESUME");
}

void GameScene::drawGameOver(IndexStrip& s) {
    drawPanel(s, 16, 20, 128, 92);
    const bool blink = (_g.tick() >> 3) & 1;
    if (_g.newHighScore()) {
        if (blink) centred(s, 50, "NEW HIGH SCORE!", kFontHeading, TextColour::Gold);
    } else {
        centred(s, 50, "GAME OVER", kFontHeading, TextColour::White);
    }
    char buf[32];
    snprintf(buf, sizeof buf, "%lu", (unsigned long)_g.score().total());
    centred(s, 74, buf, kFontHeading, TextColour::Gold);
    snprintf(buf, sizeof buf, "DISTANCE  %dM", _g.score().metres());
    textL(s, 30, 54, buf, kFontRegular, TextColour::White);
    snprintf(buf, sizeof buf, "BERRIES   %d", _g.score().strawberries());
    textL(s, 30, 62, buf, kFontRegular, TextColour::White);
    spriteL(s, assets::strawberry, 0, 112, 60);
    snprintf(buf, sizeof buf, "BEST      %lu", (unsigned long)_g.highScore());
    textL(s, 30, 72, buf, kFontRegular, TextColour::Gold);
    drawButton(s, kRetryButton, "RETRY");
    drawButton(s, kTitleButton, "TITLE");
}

}  // namespace mia
