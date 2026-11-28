#include "led.h"
#include <Arduino.h>
#include "board_pins.h"

namespace hal {
namespace {
constexpr int kChR = 3, kChG = 4, kChB = 5;   // LEDC channels (6: audio, 7: backlight)
}

void Led::begin() {
    ledcSetup(kChR, 5000, 8);
    ledcSetup(kChG, 5000, 8);
    ledcSetup(kChB, 5000, 8);
    ledcAttachPin(CYD_LED_R, kChR);
    ledcAttachPin(CYD_LED_G, kChG);
    ledcAttachPin(CYD_LED_B, kChB);
    off();
}

void Led::set(uint8_t r, uint8_t g, uint8_t b) {
    // Common anode: 255 duty = off.
    ledcWrite(kChR, 255 - r);
    ledcWrite(kChG, 255 - g);
    ledcWrite(kChB, 255 - b);
}

void Led::off() {
    _until = 0;
    set(0, 0, 0);
}

void Led::flash(uint8_t r, uint8_t g, uint8_t b, uint16_t ms) {
    _r = r; _g = g; _b = b; _len = ms; _pulse = false; _pendingStart = true;
}

void Led::pulse(uint8_t r, uint8_t g, uint8_t b, uint16_t ms) {
    _r = r; _g = g; _b = b; _len = ms; _pulse = true; _pendingStart = true;
}

void Led::tick(uint32_t now) {
    if (_pendingStart) {
        _pendingStart = false;
        _start = now;
        _until = now + _len;
        if (!_pulse) set(_r, _g, _b);
    }
    if (!_until) return;
    if ((int32_t)(now - _until) >= 0) {
        off();
        return;
    }
    if (_pulse) {
        // Triangle wave, 600 ms period.
        const uint32_t ph = (now - _start) % 600;
        const uint32_t k = ph < 300 ? ph : 600 - ph;   // 0..300
        set(_r * k / 300, _g * k / 300, _b * k / 300);
    }
}

}  // namespace hal
