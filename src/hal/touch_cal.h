// 4-corner touch calibration screen, drawn through the strip renderer.
#pragma once
#include "touch.h"
#include "game/calibration.h"
#include "gfx/renderer.h"

namespace hal {

// Runs until four targets are tapped and a valid fit is found.
mia::TouchCalibration runCalibration(gfx::Renderer& r, Touch& t);

}  // namespace hal
