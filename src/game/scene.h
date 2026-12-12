// Draws the game for the strip renderer: every screen (title, play, pause,
// game over) is composed here from the Game's state and the art assets.
#pragma once
#include "game.h"
#include "gfx/renderer.h"

namespace mia {

// Title logo animation, from the game tick (30 per second).
bool titleSparkleVisible(uint32_t tick);   // first 15 ticks of every 90
int titleSparkleFrame(uint32_t tick);      // 0-3 while visible
int titleSparkleX(uint32_t tick);          // screen x across the logo while visible
int titleBerryBob(uint32_t tick);          // 0,1,2,1 screen px, 12 ticks each

class GameScene : public gfx::Scene {
public:
    explicit GameScene(const Game& g) : _g(g) {}

    // Call once per rendered frame, before Renderer::renderFrame().
    void prepare();

    void drawStrip(gfx::IndexStrip& s) override;
    bool hudDirty() const override { return _hudDirty; }
    const gfx::Palette& palette() const override { return _g.palette(); }

private:
    void drawWorld(gfx::IndexStrip& s, bool clipHud);
    void drawHud(gfx::IndexStrip& s);
    void drawTitle(gfx::IndexStrip& s);
    void drawPause(gfx::IndexStrip& s);
    void drawGameOver(gfx::IndexStrip& s);
    void drawSlideHint(gfx::IndexStrip& s);
    bool pressed(const Rect& r) const;

    const Game& _g;
    bool _hudDirty = true;
    uint32_t _lastScore = 0xFFFFFFFF;
    int _lastLives = -1, _lastMetres = -1;
    GameState _lastState = GameState::Calibrate;
    bool _lastPausePressed = false;
};

}  // namespace mia
