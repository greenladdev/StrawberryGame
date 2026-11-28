#include "scene.h"

#include <stdio.h>
#include <string.h>

#include "assets/assets.h"
#include "gfx/font.h"
#include "gfx/tilemap.h"
#include "ui.h"

namespace mia {
namespace {

using gfx::IndexStrip;

// Palette indices (see assets_src/README.md).
constexpr uint8_t kSky = 0, kHorizon = 1, kRed = 8, kDarkRed = 9, kGold = 10, kWhite = 11,
                  kOutline = 15, kLeaf = 5, kSoil = 6;

constexpr int kWorldTopY = gfx::kPlayfieldY - 8;   // screen y of world y 0
constexpr int kFarHillsY = 44;
constexpr int kHedgeY = 70;

void centredText(IndexStrip& s, int y, const char* t, uint8_t c, int scale = 1, int shadow = -1) {
    const int x = (gfx::kLogicalW - gfx::textWidth(t, scale)) / 2;
    if (shadow >= 0) gfx::drawTextShadow(s, x, y, t, c, (uint8_t)shadow, scale);
    else gfx::drawText(s, x, y, t, c, scale);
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
    const int cam = _g.cameraX();

    // Sky: plain, a dithered band, then the paler horizon.
    for (int y = s.y0; y < s.y0 + s.h; ++y) {
        uint8_t* row = s.row(y);
        if (y < 40) {
            memset(row, kSky, gfx::kLogicalW);
        } else if (y < 48) {
            for (int x = 0; x < gfx::kLogicalW; ++x)
                row[x] = (((x + y) & 1) && y >= 40 + ((x * 7) & 3) * 2) ? kHorizon : kSky;
        } else {
            memset(row, kHorizon, gfx::kLogicalW);
        }
    }

    gfx::drawRepeatingLayer(s, assets::far_hills, kFarHillsY, gfx::layerScroll(cam, 2));
    gfx::drawRepeatingLayer(s, assets::mid_hedge, kHedgeY, gfx::layerScroll(cam, 1));

    LevelTiles tiles(_g.level());
    gfx::drawTilemap(s, assets::tiles, tiles, WORLD_ROWS, cam, kWorldTopY);

    // Entities.
    const EntityPool& pool = _g.entities();
    for (int i = 0; i < EntityPool::kSize; ++i) {
        const Entity& e = pool[i];
        if (!e.active()) continue;
        const int x = e.x - cam, y = e.y + kWorldTopY;
        switch (e.type) {
        case EntityType::Seed: gfx::drawSprite(s, assets::seed, 0, x, y); break;
        case EntityType::Strawberry:
            gfx::drawSprite(s, assets::strawberry, 0, x, y + (((_g.tick() + e.col * 5) >> 3) & 1));
            break;
        case EntityType::Golden:
            gfx::drawSprite(s, assets::golden, 0, x, y + (((_g.tick() + e.col * 5) >> 3) & 1));
            break;
        case EntityType::Slug: gfx::drawSprite(s, assets::slug, (e.age >> 3) & 1, x, y); break;
        case EntityType::Bird:
            gfx::drawSprite(s, assets::bird, (_g.tick() / 5) & 1, x, y + birdBob(_g.tick()));
            break;
        case EntityType::Bramble: gfx::drawSprite(s, assets::bramble, 0, x, y); break;
        case EntityType::Puddle: gfx::drawSprite(s, assets::puddle, 0, x, y); break;
        case EntityType::Vine: {
            // Tip (frame 1) with stem segments (frame 0) stacked up off the top.
            const int sway = ((_g.tick() + e.col * 7) >> 4) & 1;
            gfx::drawSprite(s, assets::vine, 1, x + sway, y);
            for (int sy = y - 16; sy > gfx::kPlayfieldY - 16; sy -= 16)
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
        gfx::drawSprite(s, assets::mia, _g.miaFrame(), MIA_SCREEN_X, _g.player().top() + kWorldTopY);
    }
}

void GameScene::drawHud(IndexStrip& s) {
    gfx::fillRows(s, s.y0, s.h, kOutline);
    char buf[16];
    snprintf(buf, sizeof buf, "%lu", (unsigned long)_g.score().total());
    gfx::drawText(s, 3, 5, buf, kWhite);
    for (int i = 0; i < kStartLives; ++i) {
        if (i < _g.lives()) gfx::drawSprite(s, assets::heart, 0, 48 + i * 9, 4);
        else gfx::fillRect(s, 50 + i * 9, 7, 4, 2, kDarkRed);   // empty heart slot
    }
    snprintf(buf, sizeof buf, "%dM", _g.score().metres());
    gfx::drawText(s, 92, 5, buf, kGold);
    if (_g.state() == GameState::Playing) gfx::drawSprite(s, assets::pause_icon, 0, 148, 4);
}

void GameScene::drawButton(IndexStrip& s, const Rect& r, const char* label) {
    gfx::fillRect(s, r.x, r.y, r.w, r.h, kOutline);
    gfx::fillRect(s, r.x + 1, r.y + 1, r.w - 2, r.h - 2, kRed);
    gfx::fillRect(s, r.x + 1, r.y + r.h - 3, r.w - 2, 2, kDarkRed);   // bevel
    const int tx = r.x + (r.w - gfx::textWidth(label)) / 2;
    gfx::drawTextShadow(s, tx, r.y + (r.h - 6) / 2, label, kWhite, kDarkRed);
}

void GameScene::drawPanel(IndexStrip& s, int x, int y, int w, int h) {
    gfx::fillRect(s, x, y, w, h, kOutline);
    gfx::fillRect(s, x + 1, y + 1, w - 2, h - 2, kWhite);
    gfx::fillRect(s, x + 2, y + 2, w - 4, h - 4, kOutline);
}

void GameScene::drawTitle(IndexStrip& s) {
    // Logo.
    gfx::drawSprite(s, assets::logo_berry, 0, 30, 6);
    gfx::drawSprite(s, assets::logo_berry, 0, 114, 6);
    centredText(s, 6, "MIA'S", kRed, 3, kOutline);
    centredText(s, 26, "STRAWBERRY ADVENTURE", kWhite, 1, kOutline);
    char buf[24];
    snprintf(buf, sizeof buf, "BEST %lu", (unsigned long)_g.highScore());
    centredText(s, 36, buf, kGold, 1, kOutline);
    drawButton(s, kStartButton, "START");
    drawButton(s, kMuteButton, _g.muted() ? "MUTE" : "SND");
    // Control hint on the soil.
    centredText(s, 103, "TAP = JUMP", kWhite, 1, kOutline);
    centredText(s, 111, "HOLD BOTTOM-LEFT = SLIDE", kWhite, 1, kOutline);
}

void GameScene::drawSlideHint(IndexStrip& s) {
    // Faint dotted outline of the slide zone during the first run.
    const Rect& z = kSlideZone;
    for (int x = z.x; x < z.x + z.w; x += 4) {
        gfx::fillRect(s, x, z.y, 1, 1, kWhite);
        gfx::fillRect(s, x, z.y + z.h - 1, 1, 1, kWhite);
    }
    for (int y = z.y; y < z.y + z.h; y += 4) gfx::fillRect(s, z.x + z.w - 1, y, 1, 1, kWhite);
    gfx::drawTextShadow(s, 22, z.y + 4, "SLIDE", kWhite, kOutline);
}

void GameScene::drawPause(IndexStrip& s) {
    drawPanel(s, 40, 34, 80, 50);
    centredText(s, 42, "PAUSED", kWhite, 2, kRed);
    drawButton(s, kResumeButton, "RESUME");
}

void GameScene::drawGameOver(IndexStrip& s) {
    drawPanel(s, 16, 20, 128, 92);
    const bool blink = (_g.tick() >> 3) & 1;
    if (_g.newHighScore()) {
        if (blink) centredText(s, 26, "NEW HIGH SCORE!", kGold, 1, kRed);
    } else {
        centredText(s, 26, "GAME OVER", kWhite, 1, kRed);
    }
    char buf[32];
    snprintf(buf, sizeof buf, "%lu", (unsigned long)_g.score().total());
    centredText(s, 36, buf, kGold, 2, kDarkRed);
    snprintf(buf, sizeof buf, "DISTANCE  %dM", _g.score().metres());
    gfx::drawText(s, 30, 54, buf, kWhite);
    snprintf(buf, sizeof buf, "BERRIES   %d", _g.score().strawberries());
    gfx::drawText(s, 30, 62, buf, kWhite);
    gfx::drawSprite(s, assets::strawberry, 0, 112, 60);
    snprintf(buf, sizeof buf, "BEST      %lu", (unsigned long)_g.highScore());
    gfx::drawText(s, 30, 72, buf, kGold);
    drawButton(s, kRetryButton, "RETRY");
    drawButton(s, kTitleButton, "TITLE");
    (void)kLeaf; (void)kSoil;
}

}  // namespace mia
