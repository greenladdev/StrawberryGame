// Turns raw touch-controller samples into clean Down / Move / Up events:
// pressure threshold, median-of-3 smoothing, and release debouncing (a
// release followed by new contact within kDebounceMs counts as one touch).
#pragma once
#include <stdint.h>
#include "calibration.h"

namespace mia {

enum class TouchEventType : uint8_t { Down, Move, Up };

struct TouchEvent {
    TouchEventType type;
    int16_t x, y;   // logical px
    uint32_t ms;
};

constexpr uint32_t kDebounceMs = 60;

class TouchFilter {
public:
    explicit TouchFilter(const TouchCalibration& cal, uint16_t pressureThreshold = 300)
        : _cal(cal), _threshold(pressureThreshold) {}

    void setCalibration(const TouchCalibration& cal) { _cal = cal; }

    // Feeds one sample. `contact` is the controller's own touched flag (IRQ).
    // Returns the number of events written to `out` (max 2).
    int sample(bool contact, int rawX, int rawY, int pressure, uint32_t ms, TouchEvent out[2]);

    bool down() const { return _down; }

private:
    TouchCalibration _cal;
    uint16_t _threshold;
    bool _down = false;
    bool _releasePending = false;
    uint32_t _releaseMs = 0;
    int16_t _lastX = 0, _lastY = 0;
    int _hist = 0;
    int _rx[3] = {0}, _ry[3] = {0};
};

}  // namespace mia
