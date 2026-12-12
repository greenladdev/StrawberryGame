// The touch calibration screen, drawn through the strip renderer (hardware
// independent). The calibration routine in src/hal sets the state and renders.
#pragma once
#include "gfx/renderer.h"

namespace mia {

class CalibrationScene : public gfx::Scene {
public:
    enum class Message : uint8_t { None, Thanks, Retry };

    // n = number of targets tapped so far (0-4). Target n is shown pending,
    // targets < n done, targets > n hidden.
    void setTargets(int n) { _done = n; }
    void setMessage(Message m) { _msg = m; }

    void drawStrip(gfx::IndexStrip& s) override;
    bool hudDirty() const override { return true; }
    const gfx::Palette& palette() const override;

private:
    int _done = 0;
    Message _msg = Message::None;
};

}  // namespace mia
