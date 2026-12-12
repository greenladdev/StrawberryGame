#include "font.h"

namespace gfx {
namespace {

int glyphIndex(const Font& f, char ch) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    for (int i = 0; f.chars[i]; ++i)
        if (f.chars[i] == ch) return i;
    return -1;
}

void drawGlyph(IndexStrip& s, const Image4& img, int frame, int x, int y, uint8_t shift) {
    const uint8_t base = (uint8_t)(img.bank << 4);
    for (int gy = 0; gy < img.h; ++gy) {
        const int sy = y + gy;
        if (!s.coversRow(sy)) continue;
        uint8_t* row = s.row(sy);
        for (int gx = 0; gx < img.w; ++gx) {
            const int sx = x + gx;
            if (sx < 0 || sx >= kScreenW) continue;
            uint8_t c = img.pixel(frame, gx, gy);
            if (!c) continue;
            if (c <= 3) c = (uint8_t)(c + shift);
            row[sx] = base | c;
        }
    }
}

}  // namespace

int textWidth(const char* text, const Font& f) {
    int w = 0;
    bool any = false;
    for (const char* p = text; *p; ++p) {
        int adv;
        if (*p == ' ') {
            adv = f.spaceWidth;
        } else {
            const int i = glyphIndex(f, *p);
            if (i < 0) continue;
            adv = f.widths[i];
        }
        w += (any ? f.spacing : 0) + adv;
        any = true;
    }
    return w;
}

int drawText(IndexStrip& s, int x, int y, const char* text, const Font& f, TextColour c) {
    if (y >= s.y0 + s.h || y + f.sheet->h <= s.y0) return x;   // not in this strip
    bool any = false;
    for (const char* p = text; *p; ++p) {
        if (*p == ' ') {
            x += (any ? f.spacing : 0) + f.spaceWidth;
            any = true;
            continue;
        }
        const int i = glyphIndex(f, *p);
        if (i < 0) continue;
        if (any) x += f.spacing;
        drawGlyph(s, *f.sheet, i, x, y, (uint8_t)c);
        x += f.widths[i];
        any = true;
    }
    return x;
}

}  // namespace gfx
