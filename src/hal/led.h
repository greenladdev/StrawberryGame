// On-board RGB LED (active low) with short timed effects. Call tick() every
// game tick from the main loop; it never blocks.
#pragma once
#include <stdint.h>

namespace hal {

class Led {
public:
    void begin();
    void flash(uint8_t r, uint8_t g, uint8_t b, uint16_t ms);
    void pulse(uint8_t r, uint8_t g, uint8_t b, uint16_t ms);   // breathing
    void tick(uint32_t nowMs);
    void off();

    void strawberry() { flash(0, 180, 0, 150); }     // green
    void golden() { flash(255, 150, 0, 250); }       // gold
    void hit() { flash(255, 0, 0, 200); }            // red
    void newHighScore() { pulse(255, 40, 120, 2500); }   // pink

private:
    void set(uint8_t r, uint8_t g, uint8_t b);
    uint8_t _r = 0, _g = 0, _b = 0;
    uint32_t _start = 0, _until = 0;
    uint16_t _len = 0;
    bool _pulse = false, _pendingStart = false;
};

}  // namespace hal
