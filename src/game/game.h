// The whole game, hardware free: state machine, run simulation, scoring.
// Call update() once per 30 Hz tick with that tick's input.
#pragma once
#include <stdint.h>

#include "anim.h"
#include "chunk.h"
#include "entities.h"
#include "gfx/palette.h"
#include "input.h"
#include "level.h"
#include "player.h"
#include "score.h"
#include "store.h"

namespace mia {

enum class GameState : uint8_t { Calibrate, Title, Playing, Paused, GameOver };

// Things that happened this tick (for sound and LED feedback).
enum class GameEvent : uint8_t {
    Jump, DoubleJump, Land, Seed, Strawberry, Golden, Hit, PitFall,
    GameOver, NewHighScore, MenuTap, TitleShown, SettingChange,
};

constexpr int kStartLives = 3;
constexpr int kInvulnTicks = 60;         // 2 s
constexpr int kDefeatTicks = 40;         // <= 1.5 s
constexpr int kRespawnMinTicks = 20;
constexpr int kRespawnY = 8;             // world px, Mia's sprite top while floating
constexpr int kSparkleTicks = 9;

struct GameAssets {
    const Chunk* chunks;
    int chunkCount;
    const uint64_t* chunkNext;
    int startChunk;
    const gfx::Palette* settingPalettes;   // kSettingCount entries, Mia colours applied
};

class Game {
public:
    using SeedFn = uint32_t (*)();

    Game(const GameAssets& a, Store& store, SeedFn seed);

    // Boot: pass true if touch calibration must run first.
    void begin(bool needsCalibration);
    void calibrationDone();

    void update(const InputFrame& in);

    // ---- queries for rendering / hardware -------------------------------
    GameState state() const { return _state; }
    InputMode inputMode() const {
        return _state == GameState::Playing ? InputMode::Play : InputMode::Menu;
    }
    uint32_t tick() const { return _tick; }
    bool touching() const { return _touching; }
    Point touchPoint() const { return _touch; }
    Point touchStart() const { return _touchStart; }
    int touchTicks() const { return _touchTicks; }   // ticks the current touch has been held
    int cameraX() const { return (int)(_camX >> 16); }
    // Camera in screen px (half logical px), for smooth scrolling.
    int cameraScreenX() const { return (int)(_camX >> 15); }
    int32_t speed() const { return _speed; }
    const Player& player() const { return _player; }
    int miaX() const { return cameraX() + MIA_SCREEN_X; }
    uint8_t miaFrame() const { return _miaFrame; }
    bool miaVisible() const;
    bool respawning() const { return _respawning; }
    bool dying() const { return _dyingTicks > 0; }
    int lives() const { return _lives; }
    const Score& score() const { return _score; }
    uint32_t highScore() const { return _hi; }
    bool newHighScore() const { return _newHigh; }
    bool muted() const { return _muted; }
    bool firstRun() const { return _runs <= 1; }
    const EntityPool& entities() const { return _pool; }
    const Level& level() const { return _level; }
    const gfx::Palette& palette() const { return _fader.current(); }
    bool paletteFading() const { return _fader.fading(); }
    int setting() const { return _setting; }

    int eventCount() const { return _eventCount; }
    GameEvent event(int i) const { return _events[i]; }

    // Testing hooks.
    void startRun();
    void setInvulnerable(int ticks) { _invuln = ticks; }
    int invulnTicks() const { return _invuln; }
    // Jumps straight to a setting's palette (screenshots only).
    void debugSetSetting(int s);

private:
    void emit(GameEvent e);
    void updatePlaying(const InputFrame& in);
    void loseLife(bool respawn);
    void finishRun();
    void checkCollisions();

    GameAssets _a;
    Store& _store;
    SeedFn _seed;

    GameState _state = GameState::Title;
    uint32_t _tick = 0;
    bool _touching = false;
    Point _touch{0, 0};
    Point _touchStart{0, 0};
    int _touchTicks = 0;
    int64_t _camX = 0;
    int32_t _speed = 0;
    Player _player;
    MiaAnim _anim;
    uint8_t _miaFrame = 0;
    Level _level;
    EntityPool _pool;
    Score _score;
    gfx::PaletteFader _fader;
    int _setting = 0;
    int _lives = kStartLives;
    int _invuln = 0;
    bool _respawning = false;
    int _respawnTicks = 0;
    int _dyingTicks = 0;
    int32_t _dyingVy = 0;
    uint32_t _hi = 0;
    bool _newHigh = false;
    bool _muted = false;
    int _runs = 0;

    static constexpr int kMaxEvents = 8;
    GameEvent _events[kMaxEvents];
    int _eventCount = 0;
};

}  // namespace mia
