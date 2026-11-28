// 16-colour RGB565 palettes. Indices 12..15 are reserved for Mia and never
// change when the setting palette changes.
#pragma once
#include <stdint.h>

namespace gfx {

constexpr int kPaletteSize = 16;
constexpr int kMiaFirstIndex = 12;   // 12..15: hair, skin, dress, outline

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

struct Palette {
    uint16_t c[kPaletteSize];
};

// Linear blend: t = 0 -> a, t = 256 -> b (per channel, in RGB565 space).
uint16_t blend565(uint16_t a, uint16_t b, int t);
Palette blendPalettes(const Palette& a, const Palette& b, int t);

// Copies indices 12..15 from `mia` over `setting`.
Palette withMiaColours(const Palette& setting, const Palette& mia);

// Runs a palette fade over a fixed number of ticks.
class PaletteFader {
public:
    void set(const Palette& p);                    // jump, no fade
    void fadeTo(const Palette& target, int ticks);
    void tick();
    bool fading() const { return _elapsed < _duration; }
    const Palette& current() const { return _current; }
    const Palette& target() const { return _to; }

private:
    Palette _from{}, _to{}, _current{};
    int _duration = 0, _elapsed = 0;
};

}  // namespace gfx
