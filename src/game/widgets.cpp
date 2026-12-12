#include "widgets.h"
#include "assets/assets.h"

namespace mia {
namespace {

constexpr int kPiece = 8;   // card piece size
enum CardPiece { kTL, kT, kTR, kL, kFill, kR, kBL, kB, kBR };

// Button / pill art: rows of the lip under the face (normal frames).
constexpr int kButtonLip = 4, kPillLip = 3;
constexpr int kPressDrop = 2;   // the pressed frames sit this much lower
constexpr int kPillMaxW = 36;   // leaves a margin inside the pause zone at the screen edge

static_assert(assets::card_w == kPiece && assets::card_h == kPiece && assets::card_frames == 9,
              "card.png: nine 8x8 pieces");
static_assert(assets::button_h == 30 && assets::button_frames == 6, "button.png: 6 frames, 30 tall");
static_assert(assets::pill_h == 22 && assets::pill_frames == 6, "pill.png: 6 frames, 22 tall");
static_assert(assets::icons_w == 16 && assets::icons_h == 16 && assets::icons_frames == kIconDownArrow + 1,
              "icons.png: one 16x16 frame per Icon");
static_assert(assets::hud_bar_w == gfx::kScreenW && assets::hud_bar_h == gfx::kHudH,
              "hud_bar.png must cover the HUD band");

// Repeats piece `frame` of `img` across [x0, x1) at row y, clipping the last copy.
void hRepeat(gfx::IndexStrip& s, const gfx::Image4& img, int frame, int x0, int x1, int y) {
    for (int x = x0; x < x1; x += img.w) {
        if (x + img.w <= x1) {
            gfx::drawSprite(s, img, frame, x, y);
        } else {
            for (int yy = 0; yy < img.h; ++yy) {
                if (!s.coversRow(y + yy)) continue;
                uint8_t* row = s.row(y + yy);
                for (int xx = 0; x + xx < x1; ++xx) {
                    if (x + xx < 0 || x + xx >= gfx::kScreenW) continue;
                    const uint8_t c = img.pixel(frame, xx, yy);
                    if (c) row[x + xx] = gfx::bankIndex(img.bank, c);
                }
            }
        }
    }
}

// Three-piece horizontal widget (left cap, repeating middle, right cap).
void drawThreePiece(gfx::IndexStrip& s, const gfx::Image4& img, int firstFrame, int x, int y, int w) {
    gfx::drawSprite(s, img, firstFrame + 0, x, y);
    hRepeat(s, img, firstFrame + 1, x + img.w, x + w - img.w, y);
    gfx::drawSprite(s, img, firstFrame + 2, x + w - img.w, y);
}

}  // namespace

void centredText(gfx::IndexStrip& s, int y, const char* t, const gfx::Font& f, gfx::TextColour c) {
    centredTextIn(s, 0, gfx::kScreenW, y, t, f, c);
}

void centredTextIn(gfx::IndexStrip& s, int x, int w, int y, const char* t, const gfx::Font& f,
                   gfx::TextColour c) {
    if (y >= s.y0 + s.h || y + f.sheet->h <= s.y0) return;   // not in this strip
    gfx::drawText(s, x + (w - gfx::textWidth(t, f)) / 2, y, t, f, c);
}

void drawCardPx(gfx::IndexStrip& s, int x, int y, int w, int h, bool vines) {
    const int vineOver = vines ? 4 : 0;   // the vines overhang the card
    if (y - vineOver >= s.y0 + s.h || y + h + vineOver <= s.y0) return;
    const gfx::Image4& p = assets::card;
    const int x1 = x + w, y1 = y + h;
    // Fill and edges first, then corners on top.
    gfx::fillRect(s, x + kPiece, y + kPiece, w - 2 * kPiece, h - 2 * kPiece,
                  gfx::bankIndex(p.bank, p.pixel(kFill, 0, 0)));
    hRepeat(s, p, kT, x + kPiece, x1 - kPiece, y);
    hRepeat(s, p, kB, x + kPiece, x1 - kPiece, y1 - kPiece);
    for (int yy = y + kPiece; yy < y1 - kPiece; yy += kPiece) {
        const int rows = (y1 - kPiece - yy < kPiece) ? y1 - kPiece - yy : kPiece;
        for (int r = 0; r < rows; ++r) {
            if (!s.coversRow(yy + r)) continue;
            uint8_t* row = s.row(yy + r);
            for (int c = 0; c < kPiece; ++c) {
                const uint8_t l = p.pixel(kL, c, r), rr = p.pixel(kR, c, r);
                if (l && x + c >= 0 && x + c < gfx::kScreenW) row[x + c] = gfx::bankIndex(p.bank, l);
                const int xr = x1 - kPiece + c;
                if (rr && xr >= 0 && xr < gfx::kScreenW) row[xr] = gfx::bankIndex(p.bank, rr);
            }
        }
    }
    gfx::drawSprite(s, p, kTL, x, y);
    gfx::drawSprite(s, p, kTR, x1 - kPiece, y);
    gfx::drawSprite(s, p, kBL, x, y1 - kPiece);
    gfx::drawSprite(s, p, kBR, x1 - kPiece, y1 - kPiece);
    if (vines) {
        gfx::drawSprite(s, assets::card_vine, 0, x - 4, y - 4);
        gfx::drawSprite(s, assets::card_vine, 1, x1 - 12, y1 - 12);
    }
}

bool buttonPressed(const Rect& r, bool touching, Point touch, Point start, int heldTicks) {
    return touching && heldTicks <= kTapMaxTicks && r.contains(touch.x, touch.y) &&
           r.contains(start.x, start.y);
}

void drawButton(gfx::IndexStrip& s, const Rect& r, const char* label, bool pressed) {
    const gfx::Image4& b = assets::button;
    const int x = r.x * 2, y = r.y * 2, w = r.w * 2;
    drawThreePiece(s, b, pressed ? 3 : 0, x, y, w);
    const int ty = y + (b.h - kButtonLip - kFontRegular.sheet->h) / 2 + (pressed ? kPressDrop : 0);
    centredTextIn(s, x, w, ty, label, kFontRegular, gfx::TextColour::White);
}

void drawIconButton(gfx::IndexStrip& s, const Rect& r, Icon icon, bool pressed) {
    const gfx::Image4& p = assets::pill;
    const int w = (r.w * 2 < kPillMaxW) ? r.w * 2 : kPillMaxW;
    const int x = r.x * 2 + (r.w * 2 - w) / 2;
    const int y = r.y * 2 + (r.h * 2 - p.h) / 2;
    drawThreePiece(s, p, pressed ? 3 : 0, x, y, w);
    drawIcon(s, icon, x + (w - 16) / 2, y + (p.h - kPillLip - 16) / 2 + (pressed ? kPressDrop : 0));
}

void drawIcon(gfx::IndexStrip& s, Icon icon, int x, int y) {
    gfx::drawSprite(s, assets::icons, icon, x, y);
}

void drawHudBar(gfx::IndexStrip& s) {
    // The vine hangs below the plank: the sky's top colour shows between its leaves.
    gfx::fillRows(s, s.y0, s.h, gfx::bankIndex(6, 1));
    gfx::drawSprite(s, assets::hud_bar, 0, 0, 0);
}

}  // namespace mia
