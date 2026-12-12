#include "touch_cal.h"
#include <Arduino.h>

#include "game/cal_scene.h"

namespace hal {
namespace {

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

mia::TouchCalibration runCalibration(gfx::Renderer& r, Touch& t) {
    mia::CalibrationScene scene;
    auto show = [&](int done, mia::CalibrationScene::Message m) {
        scene.setTargets(done);
        scene.setMessage(m);
        r.forceFullRedraw();
        r.renderFrame(scene);
    };
    for (;;) {
        mia::Point raw[4], logical[4];
        for (int i = 0; i < 4; ++i) {
            logical[i] = mia::kCalTargets[i];
            show(i, mia::CalibrationScene::Message::None);
            raw[i] = waitForTap(t);
            Serial.printf("cal %d: raw %d,%d\n", i, raw[i].x, raw[i].y);
        }
        show(4, mia::CalibrationScene::Message::None);

        mia::TouchCalibration cal;
        if (mia::TouchCalibration::solve(raw, logical, 4, cal)) {
            // Check: the fit must put each tap within 6 logical px of its target.
            bool ok = true;
            for (int i = 0; i < 4; ++i) {
                mia::Point p = cal.map(raw[i].x, raw[i].y);
                if (abs(p.x - logical[i].x) > 6 || abs(p.y - logical[i].y) > 6) ok = false;
            }
            if (ok) {
                show(4, mia::CalibrationScene::Message::Thanks);
                delay(600);
                return cal;
            }
        }
        show(4, mia::CalibrationScene::Message::Retry);
        delay(1500);
    }
}

}  // namespace hal
