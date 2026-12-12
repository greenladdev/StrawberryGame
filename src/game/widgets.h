// UI widgets drawn from the UI kit sheets (bank 12) and the fonts. Rects from
// ui.h / input.h are logical; the *Px functions take screen pixels.
#pragma once
#include "fonts.h"
#include "gfx/image.h"
#include "input.h"

namespace mia {

enum Icon : uint8_t {
    kIconHeart = 0, kIconHeartEmpty, kIconStrawberry, kIconFlag, kIconTrophy,
    kIconPause, kIconSpeaker, kIconSpeakerMuted, kIconDownArrow,
};

// Text centred horizontally on the screen / in a screen-px box.
void centredText(gfx::IndexStrip& s, int y, const char* t, const gfx::Font& f, gfx::TextColour c);
void centredTextIn(gfx::IndexStrip& s, int x, int w, int y, const char* t, const gfx::Font& f,
                   gfx::TextColour c);

// Paper card. Rounded corners leave the outermost corner pixels transparent.
void drawCardPx(gfx::IndexStrip& s, int x, int y, int w, int h, bool vines = true);
inline void drawCard(gfx::IndexStrip& s, int xL, int yL, int wL, int hL) {
    drawCardPx(s, xL * 2, yL * 2, wL * 2, hL * 2);
}

// True while a held touch would fire r as a tap on release: it began inside r,
// is still inside r, and hasn't been held longer than a tap allows.
bool buttonPressed(const Rect& r, bool touching, Point touch, Point start, int heldTicks);
// Glossy button filling logical rect r (r.h must be 15 for `button`).
void drawButton(gfx::IndexStrip& s, const Rect& r, const char* label, bool pressed);
// Pill-shaped icon button (22 px tall) centred in logical rect r.
void drawIconButton(gfx::IndexStrip& s, const Rect& r, Icon icon, bool pressed);

void drawIcon(gfx::IndexStrip& s, Icon icon, int x, int y);   // screen px, 16x16
// The wooden top bar over rows 0..kHudH-1, on the top sky colour.
void drawHudBar(gfx::IndexStrip& s);

}  // namespace mia
