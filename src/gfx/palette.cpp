#include "palette.h"

namespace gfx {

uint16_t blend565(uint16_t a, uint16_t b, int t) {
    if (t <= 0) return a;
    if (t >= 256) return b;
    const int ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
    const int br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
    const int r = ar + (((br - ar) * t) >> 8);
    const int g = ag + (((bg - ag) * t) >> 8);
    const int bl = ab + (((bb - ab) * t) >> 8);
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

Palette blendPalettes(const Palette& a, const Palette& b, int t) {
    Palette out;
    for (int i = 0; i < kPaletteSize; ++i) out.c[i] = blend565(a.c[i], b.c[i], t);
    return out;
}

Palette withMiaColours(const Palette& setting, const Palette& mia) {
    Palette out = setting;
    for (int i = kMiaFirstIndex; i < kPaletteSize; ++i) out.c[i] = mia.c[i];
    return out;
}

void PaletteFader::set(const Palette& p) {
    _from = _to = _current = p;
    _duration = _elapsed = 0;
}

void PaletteFader::fadeTo(const Palette& target, int ticks) {
    if (ticks <= 0) { set(target); return; }
    _from = _current;
    _to = target;
    _duration = ticks;
    _elapsed = 0;
}

void PaletteFader::tick() {
    if (!fading()) return;
    ++_elapsed;
    _current = (_elapsed >= _duration) ? _to
                                       : blendPalettes(_from, _to, (_elapsed * 256) / _duration);
}

}  // namespace gfx
