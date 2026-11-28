// XPT2046 touch on the CYD's separate touch pins. A FreeRTOS task on core 0
// samples at ~120 Hz, filters (game/touch_filter) and queues clean events.
#pragma once
#include <stdint.h>
#include "game/calibration.h"
#include "game/touch_filter.h"

namespace hal {

struct RawTouch {
    bool contact;
    uint16_t x, y, z;
};

class Touch {
public:
    bool begin();                                   // driver only, no task
    RawTouch readRaw();                             // direct read (calibration screen)
    void startTask(const mia::TouchCalibration& cal);
    void setCalibration(const mia::TouchCalibration& cal);
    // Non-blocking. Returns false when no event is waiting.
    bool poll(mia::TouchEvent& e);
    uint32_t samplesPerSecond() const { return _rate; }

private:
    static void taskEntry(void* self);
    void taskLoop();
    void* _queue = nullptr;
    volatile uint32_t _rate = 0;
    volatile bool _calDirty = false;
    mia::TouchCalibration _pendingCal{};
};

}  // namespace hal
