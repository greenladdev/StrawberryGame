// 4-corner touch calibration screen, drawn directly with LovyanGFX.
#pragma once
#include "display.h"
#include "touch.h"
#include "game/calibration.h"

namespace hal {

// Runs until four targets are tapped and a valid fit is found.
mia::TouchCalibration runCalibration(CydDisplay& d, Touch& t);

}  // namespace hal
