// Detects which display controller is fitted to the CYD by reading its ID
// over a bit-banged SPI link, before LovyanGFX takes over the bus.
#pragma once
#include <stdint.h>

namespace hal {

enum class PanelType : uint8_t { ST7789, ILI9341 };

struct PanelDetectResult {
    PanelType type;
    bool detected;        // false => fallback/override used
    bool overridden;      // CYD_PANEL build flag was set
    uint32_t rddid;       // raw 32 bits clocked after RDDID (0x04)
    uint32_t rdid4;       // raw 32 bits clocked after RDID4 (0xD3)
};

PanelDetectResult detectPanel();
const char* panelName(PanelType t);

}  // namespace hal
