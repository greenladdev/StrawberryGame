// Persistent storage interface (NVS on the device, in-memory in tests).
#pragma once
#include <stdint.h>
#include "calibration.h"

namespace mia {

class Store {
public:
    virtual ~Store() = default;
    virtual uint32_t loadHighScore() = 0;
    virtual void saveHighScore(uint32_t v) = 0;
    virtual bool loadMuted() = 0;
    virtual void saveMuted(bool m) = 0;
    // Returns false if no (valid) calibration is stored.
    virtual bool loadCalibration(TouchCalibration& out) = 0;
    virtual void saveCalibration(const TouchCalibration& c) = 0;
};

// Simple RAM-only store (tests, and fallback when NVS is unavailable).
class MemoryStore : public Store {
public:
    uint32_t loadHighScore() override { return hi; }
    void saveHighScore(uint32_t v) override { hi = v; ++hiWrites; }
    bool loadMuted() override { return muted; }
    void saveMuted(bool m) override { muted = m; }
    bool loadCalibration(TouchCalibration& out) override { if (hasCal) out = cal; return hasCal; }
    void saveCalibration(const TouchCalibration& c) override { cal = c; hasCal = true; }

    uint32_t hi = 0;
    int hiWrites = 0;
    bool muted = false;
    bool hasCal = false;
    TouchCalibration cal{};
};

}  // namespace mia
