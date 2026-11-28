#include "touch_cal.h"
#include <Arduino.h>

namespace hal {
namespace {

constexpr uint16_t kBg = 0x18E3;        // dark plum
constexpr uint16_t kTarget = 0xF9F5;    // strawberry pink
constexpr uint16_t kDone = 0x07E0;

void drawTarget(CydDisplay& d, mia::Point p, uint16_t c) {
    const int x = p.x * 2 + 1, y = p.y * 2 + 1;
    d.drawCircle(x, y, 10, c);
    d.drawFastHLine(x - 14, y, 29, c);
    d.drawFastVLine(x, y - 14, 29, c);
}

// Waits for a firm press and release; returns the averaged raw position.
mia::Point waitForTap(Touch& t) {
    // wait for release of any previous touch
    while (t.readRaw().contact) delay(10);
    delay(80);
    long sx = 0, sy = 0;
    int n = 0;
    for (;;) {
        RawTouch r = t.readRaw();
        if (r.contact) {
            sx += r.x;
            sy += r.y;
            ++n;
        } else if (n >= 8) {
            break;
        } else {
            n = 0; sx = sy = 0;   // too short: ignore and keep waiting
        }
        delay(10);
    }
    return mia::Point{(int16_t)(sx / n), (int16_t)(sy / n)};
}

}  // namespace

mia::TouchCalibration runCalibration(CydDisplay& d, Touch& t) {
    for (;;) {
        d.fillScreen(kBg);
        d.setTextColor(TFT_WHITE, kBg);
        d.setTextDatum(lgfx::middle_center);
        d.setTextSize(2);
        d.drawString("Touch setup", d.width() / 2, 90);
        d.setTextSize(1);
        d.drawString("Tap the centre of each target", d.width() / 2, 120);
        d.drawString("(use a fingernail or stylus)", d.width() / 2, 134);

        mia::Point raw[4], logical[4];
        for (int i = 0; i < 4; ++i) {
            logical[i] = mia::kCalTargets[i];
            drawTarget(d, logical[i], kTarget);
            raw[i] = waitForTap(t);
            drawTarget(d, logical[i], kDone);
            Serial.printf("cal %d: raw %d,%d\n", i, raw[i].x, raw[i].y);
        }

        mia::TouchCalibration cal;
        if (mia::TouchCalibration::solve(raw, logical, 4, cal)) {
            // Check: the fit must put each tap within 6 logical px of its target.
            bool ok = true;
            for (int i = 0; i < 4; ++i) {
                mia::Point p = cal.map(raw[i].x, raw[i].y);
                if (abs(p.x - logical[i].x) > 6 || abs(p.y - logical[i].y) > 6) ok = false;
            }
            if (ok) {
                d.setTextSize(2);
                d.drawString("Thanks!", d.width() / 2, 170);
                delay(600);
                d.setTextDatum(lgfx::top_left);
                return cal;
            }
        }
        d.setTextSize(1);
        d.drawString("That didn't line up - let's try again", d.width() / 2, 170);
        delay(1500);
    }
}

}  // namespace hal
