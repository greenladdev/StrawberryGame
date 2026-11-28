// LovyanGFX device for the CYD with the panel class chosen at runtime.
#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#include "panel_detect.h"

// Per-panel colour settings. Defaults are refined during hardware bring-up
// (task 2.4) and can be overridden with build flags.
#ifndef CYD_ST7789_INVERT
#define CYD_ST7789_INVERT false
#endif
#ifndef CYD_ST7789_BGR
#define CYD_ST7789_BGR false
#endif
#ifndef CYD_ILI9341_INVERT
#define CYD_ILI9341_INVERT false
#endif
#ifndef CYD_ILI9341_BGR
#define CYD_ILI9341_BGR false
#endif
// LovyanGFX rotation giving landscape (1 or 3; chosen in task 2.4).
#ifndef CYD_ROTATION
#define CYD_ROTATION 1
#endif

namespace hal {

class CydDisplay : public lgfx::LGFX_Device {
public:
    // Configures bus + chosen panel + backlight and calls init().
    bool begin(PanelType type);

    PanelType panelType() const { return _type; }
    void setSpiClock(uint32_t hz) { _bus.setClock(hz); }
    uint32_t spiClock() const { return _bus.getClock(); }

private:
    lgfx::Bus_SPI _bus;
    lgfx::Panel_ST7789 _st7789;
    lgfx::Panel_ILI9341 _ili9341;
    lgfx::Light_PWM _light;
    PanelType _type = PanelType::ST7789;
};

}  // namespace hal
