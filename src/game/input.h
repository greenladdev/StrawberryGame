// Maps touch events to per-tick game input.
//
// Play mode:  touch-down in the slide zone (bottom-left quarter) => slide while
//             held; touch-down on the pause icon => pause; anywhere else =>
//             jump press (on touch-down), jump held, jump release. A touch keeps
//             the meaning of the zone it started in until released.
// Menu mode:  a press + release within 500 ms becomes a Tap with both points;
//             buttons fire only if both points are inside them.
#pragma once
#include <stdint.h>
#include "touch_filter.h"

namespace mia {

struct Rect {
    int16_t x, y, w, h;
    bool contains(int px, int py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

// Bottom-left quarter of the 160x120 logical screen.
constexpr Rect kSlideZone{0, 60, 80, 60};
// Pause icon, top-right of the HUD (a generous target).
constexpr Rect kPauseZone{140, 0, 20, 16};
constexpr uint32_t kTapMaxMs = 500;
constexpr int kTapMaxTicks = (int)(kTapMaxMs * 30 / 1000);   // at 30 ticks per second

struct Tap {
    Point down, up;
    bool inside(const Rect& r) const {
        return r.contains(down.x, down.y) && r.contains(up.x, up.y);
    }
};

struct InputFrame {
    // play
    uint8_t jumpPresses = 0;   // touch-downs in the jump zone this tick
    bool jumpHeld = false;     // jump-zone touch is down at end of tick
    bool jumpReleased = false; // a jump-zone touch ended this tick
    bool slideHeld = false;
    bool pausePressed = false;
    // any mode
    bool touching = false;     // a finger is down at the end of the tick
    Point touch{0, 0};         // its latest position (logical px) while touching
    Point touchStart{0, 0};    // where it touched down
    // menu
    static constexpr int kMaxTaps = 4;
    uint8_t tapCount = 0;
    Tap taps[kMaxTaps];

    bool tapped(const Rect& r) const {
        for (int i = 0; i < tapCount; ++i) if (taps[i].inside(r)) return true;
        return false;
    }
};

enum class InputMode : uint8_t { Play, Menu };

class InputMapper {
public:
    void setMode(InputMode m);
    InputMode mode() const { return _mode; }

    // Feed every event that arrived since the last tick, then call endTick().
    void onEvent(const TouchEvent& e);
    InputFrame endTick();

private:
    enum class Zone : uint8_t { None, Jump, Slide, Pause, Menu };
    InputMode _mode = InputMode::Menu;
    Zone _zone = Zone::None;
    InputFrame _f;
    Point _downAt{0, 0};
    Point _lastAt{0, 0};
    uint32_t _downMs = 0;
};

}  // namespace mia
