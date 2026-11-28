#include "touch_filter.h"

namespace mia {
namespace {
int median3(int a, int b, int c) {
    if (a > b) { int t = a; a = b; b = t; }
    if (b > c) { b = c; }
    return a > b ? a : b;
}
}  // namespace

int TouchFilter::sample(bool contact, int rawX, int rawY, int pressure, uint32_t ms,
                        TouchEvent out[2]) {
    int n = 0;
    const bool pressed = contact && pressure >= _threshold;

    if (!pressed) {
        _hist = 0;
        if (_down && !_releasePending) {
            _releasePending = true;
            _releaseMs = ms;
        }
        if (_releasePending && ms - _releaseMs >= kDebounceMs) {
            _releasePending = false;
            _down = false;
            out[n++] = TouchEvent{TouchEventType::Up, _lastX, _lastY, _releaseMs};
        }
        return n;
    }

    // Median-of-3 smoothing over the current contact.
    if (_hist < 3) {
        _rx[_hist] = rawX;
        _ry[_hist] = rawY;
        ++_hist;
        if (_hist < 3) {
            for (int i = _hist; i < 3; ++i) { _rx[i] = rawX; _ry[i] = rawY; }
        }
    } else {
        _rx[0] = _rx[1]; _rx[1] = _rx[2]; _rx[2] = rawX;
        _ry[0] = _ry[1]; _ry[1] = _ry[2]; _ry[2] = rawY;
    }
    const Point p = _cal.map(median3(_rx[0], _rx[1], _rx[2]), median3(_ry[0], _ry[1], _ry[2]));

    if (_releasePending) {
        // Contact came back within the debounce window: same touch continues.
        _releasePending = false;
    }
    if (!_down) {
        _down = true;
        out[n++] = TouchEvent{TouchEventType::Down, p.x, p.y, ms};
    } else if (p.x != _lastX || p.y != _lastY) {
        out[n++] = TouchEvent{TouchEventType::Move, p.x, p.y, ms};
    }
    _lastX = p.x;
    _lastY = p.y;
    return n;
}

}  // namespace mia
