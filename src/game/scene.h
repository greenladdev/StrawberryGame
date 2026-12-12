// Draws the game for the strip renderer: every screen (title, play, pause,
// game over) is composed here from the Game's state and the art assets.
#pragma once
#include "game.h"
#include "gfx/renderer.h"

namespace mia {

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
