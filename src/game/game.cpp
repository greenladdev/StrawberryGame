#include "game.h"
#include "difficulty.h"
#include "ui.h"

namespace mia {

Game::Game(const GameAssets& a, Store& store, SeedFn seed)
    : _a(a), _store(store), _seed(seed),
      _level(a.chunks, a.chunkCount, a.chunkNext, a.startChunk) {}

void Game::begin(bool needsCalibration) {
    _hi = _store.loadHighScore();
    _muted = _store.loadMuted();
    _fader.set(_a.settingPalettes[0]);
    // The title screen shows a running Mia over the start of a level.
    _level.reset(1);
    _player.placeOnSurface((WORLD_ROWS - _a.chunks[_a.startChunk].entry) * TILE);
    if (needsCalibration) {
        _state = GameState::Calibrate;
    } else {
        _state = GameState::Title;
        emit(GameEvent::TitleShown);
    }
}

void Game::calibrationDone() {
    _state = GameState::Title;
    emit(GameEvent::TitleShown);
}

void Game::emit(GameEvent e) {
    if (_eventCount < kMaxEvents) _events[_eventCount++] = e;
}

bool Game::miaVisible() const {
    if (_respawning) return (_tick >> 2) & 1;
    if (_invuln > 0 && _dyingTicks == 0) return (_tick >> 2) & 1;
    return true;
}

void Game::startRun() {
    ++_runs;
    _camX = 0;
    _speed = speedAt(0);
    _pool.clear();
    _level.reset(_seed());
    _score.reset();
    _lives = kStartLives;
    _invuln = 0;
    _respawning = false;
    _dyingTicks = 0;
    _newHigh = false;
    _setting = 0;
    _fader.set(_a.settingPalettes[0]);
    _anim = MiaAnim{};
    _player = Player{};
    _player.placeOnSurface((WORLD_ROWS - _a.chunks[_a.startChunk].entry) * TILE);
    _state = GameState::Playing;
}

void Game::debugSetSetting(int s) {
    if (s < 0 || s >= kSettingCount) return;
    _setting = s;
    _fader.set(_a.settingPalettes[s]);
}

void Game::update(const InputFrame& in) {
    _eventCount = 0;
    ++_tick;
    _touching = in.touching;
    _touch = in.touch;
    _touchStart = in.touchStart;
    _touchTicks = in.touching ? (_touchTicks < 1000 ? _touchTicks + 1 : _touchTicks) : 0;
    _fader.tick();

    switch (_state) {
    case GameState::Calibrate:
        break;

    case GameState::Title: {
        // Mia runs in place over a slowly scrolling start chunk.
        _camX += speedAt(0) / 2;
        if (cameraX() > 6 * TILE) _camX = 0;
        _miaFrame = _anim.update(_player, speedAt(0), false);
        if (in.tapped(kStartButton)) {
            emit(GameEvent::MenuTap);
            startRun();
        } else if (in.tapped(kMuteButton)) {
            _muted = !_muted;
            _store.saveMuted(_muted);
            emit(GameEvent::MenuTap);
        }
        break;
    }

    case GameState::Playing:
        if (in.pausePressed && _dyingTicks == 0) {
            _state = GameState::Paused;
            emit(GameEvent::MenuTap);
            break;
        }
        updatePlaying(in);
        break;

    case GameState::Paused:
        if (in.tapped(kResumeButton)) {
            _state = GameState::Playing;
            emit(GameEvent::MenuTap);
        }
        break;

    case GameState::GameOver:
        if (in.tapped(kRetryButton)) {
            emit(GameEvent::MenuTap);
            startRun();
        } else if (in.tapped(kTitleButton)) {
            emit(GameEvent::MenuTap);
            _state = GameState::Title;
            _camX = 0;
            _level.reset(1);
            _pool.clear();
            _fader.fadeTo(_a.settingPalettes[0], kSettingFadeTicks);
            _player = Player{};
            _player.placeOnSurface((WORLD_ROWS - _a.chunks[_a.startChunk].entry) * TILE);
            emit(GameEvent::TitleShown);
        }
        break;
    }
}

void Game::updatePlaying(const InputFrame& in) {
    _pool.tickAges();
    for (int i = 0; i < EntityPool::kSize; ++i) {   // expire sparkles
        Entity& e = _pool[i];
        if (e.type == EntityType::Sparkle && e.age >= kSparkleTicks) e.type = EntityType::None;
    }

    // Defeat animation: Mia pops up and falls off screen; world stops.
    if (_dyingTicks > 0) {
        _dyingVy += PHYS_GRAVITY;
        _player.y += _dyingVy;
        _miaFrame = kMiaHurt;
        if (--_dyingTicks == 0) finishRun();
        return;
    }

    // Scroll.
    _speed = speedAt(cameraX());
    _camX += _speed;
    const int cam = cameraX();
    _score.setDistancePx(cam);
    _level.update(cam, _score.metres(), _pool);
    _pool.despawnBefore(cam - TILE);
    _pool.moveInsects(miaX());

    // Setting changes every 1000 m.
    const int setting = settingForMetres(_score.metres());
    if (setting != _setting) {
        _setting = setting;
        _fader.fadeTo(_a.settingPalettes[setting], kSettingFadeTicks);
        emit(GameEvent::SettingChange);
    }

    if (_invuln > 0) --_invuln;

    // Respawn: float until there is ground below, then drop.
    if (_respawning) {
        ++_respawnTicks;
        _miaFrame = kMiaFall;
        if (_respawnTicks >= kRespawnMinTicks &&
            findSurfaceBelow(_level, miaX(), _player.top() + MIA_H, WORLD_ROWS * TILE) >= 0) {
            _respawning = false;
            _player.vy = 0;
            _player.grounded = false;
            _player.doubleUsed = true;   // no mid-air jump straight out of the bubble
            _invuln = kInvulnTicks;
        }
        return;
    }

    PlayerInput pin;
    pin.jumpPresses = in.jumpPresses;
    pin.jumpHeld = in.jumpHeld;
    pin.slideHeld = in.slideHeld;
    const StepResult r = _player.step(_level, miaX(), pin);
    if (_player.justJumped) emit(GameEvent::Jump);
    if (_player.justDoubleJumped) {
        emit(GameEvent::DoubleJump);
        _anim.onDoubleJump();
    }
    if (_player.justLanded) emit(GameEvent::Land);

    if (r != StepResult::Ok) {
        emit(r == StepResult::Fell ? GameEvent::PitFall : GameEvent::Hit);
        loseLife(true);
        return;
    }

    _miaFrame = _anim.update(_player, _speed, false);
    checkCollisions();
}

void Game::checkCollisions() {
    const int x = miaX();
    const Box hurt{x + MIA_BOX_X, _player.boxTop(), MIA_BOX_W, _player.boxBottom() - _player.boxTop()};
    const Box grab{x + 3, _player.top(), 10, MIA_H};   // pickups use a bigger box
    for (int i = 0; i < EntityPool::kSize; ++i) {
        Entity& e = _pool[i];
        if (!e.active()) continue;
        if (isPickup(e.type) && grab.overlaps(e.box(_tick))) {
            _score.collect(e.type);
            emit(e.type == EntityType::Seed ? GameEvent::Seed
                 : e.type == EntityType::Golden ? GameEvent::Golden : GameEvent::Strawberry);
            const int ex = e.x, ey = e.y;
            e = Entity{};
            e.type = EntityType::Sparkle;
            e.x = ex;
            e.y = ey;
        } else if (isHazard(e.type) && _invuln == 0 && hurt.overlaps(e.box(_tick))) {
            emit(GameEvent::Hit);
            loseLife(false);
            if (_lives == 0) return;
        }
    }
}

void Game::loseLife(bool respawn) {
    _score.onHit();
    if (_lives > 0) --_lives;
    if (_lives == 0) {
        _dyingTicks = kDefeatTicks;
        _dyingVy = -PHYS_JUMP_VY;
        _miaFrame = kMiaHurt;
        return;
    }
    _invuln = kInvulnTicks;
    if (respawn) {
        _respawning = true;
        _respawnTicks = 0;
        _player = Player{};
        _player.y = kRespawnY << 16;
    }
}

void Game::finishRun() {
    _state = GameState::GameOver;
    const uint32_t s = _score.total();
    if (s > _hi) {
        _hi = s;
        _newHigh = true;
        _store.saveHighScore(s);   // only written here, and only when beaten
        emit(GameEvent::NewHighScore);
    } else {
        _newHigh = false;
        emit(GameEvent::GameOver);
    }
}

}  // namespace mia
