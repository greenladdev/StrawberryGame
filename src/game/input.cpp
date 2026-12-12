#include "input.h"

namespace mia {

void InputMapper::setMode(InputMode m) {
    if (m == _mode) return;
    _mode = m;
    // A touch in progress keeps no meaning across a mode change.
    _zone = Zone::None;
    _f = InputFrame{};
}

void InputMapper::onEvent(const TouchEvent& e) {
    switch (e.type) {
    case TouchEventType::Down:
        _downAt = Point{e.x, e.y};
        _lastAt = _downAt;
        _downMs = e.ms;
        if (_mode == InputMode::Menu) {
            _zone = Zone::Menu;
        } else if (kPauseZone.contains(e.x, e.y)) {
            _zone = Zone::Pause;
            _f.pausePressed = true;
        } else if (kSlideZone.contains(e.x, e.y)) {
            _zone = Zone::Slide;
        } else {
            _zone = Zone::Jump;
            if (_f.jumpPresses < 255) ++_f.jumpPresses;
        }
        break;
    case TouchEventType::Move:
        _lastAt = Point{e.x, e.y};  // zone stays fixed at touch-down
        break;
    case TouchEventType::Up:
        if (_zone == Zone::Jump) {
            _f.jumpReleased = true;
        } else if (_zone == Zone::Menu && e.ms - _downMs <= kTapMaxMs &&
                   _f.tapCount < InputFrame::kMaxTaps) {
            _f.taps[_f.tapCount++] = Tap{_downAt, Point{e.x, e.y}};
        }
        _zone = Zone::None;
        break;
    }
}

InputFrame InputMapper::endTick() {
    InputFrame out = _f;
    out.jumpHeld = (_zone == Zone::Jump);
    out.slideHeld = (_zone == Zone::Slide);
    out.touching = (_zone != Zone::None);
    out.touch = _lastAt;
    out.touchStart = _downAt;
    _f = InputFrame{};
    return out;
}

}  // namespace mia
