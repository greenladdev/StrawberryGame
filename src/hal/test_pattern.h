#pragma once
#include "display.h"
#include "panel_detect.h"

namespace hal {
// Bring-up test pattern + SPI clock sweep. Only available with -DCYD_TEST_PATTERN=1.
void runTestPattern(CydDisplay& d, const PanelDetectResult& det);
}
