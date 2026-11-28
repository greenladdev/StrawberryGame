// Maps raw XPT2046 readings to logical screen coordinates with a 2D affine
// transform, so rotated / mirrored / swapped touch axes are all handled.
#pragma once
#include <stdint.h>

namespace mia {

struct Point { int16_t x, y; };

struct TouchCalibration {
    // logical_x = (ax*rx + bx*ry + cx) / 65536, likewise for y.
    int32_t ax, bx, cx;
    int32_t ay, by, cy;

    Point map(int rx, int ry) const;

    // Fits a calibration from N >= 3 (raw, logical) pairs by least squares.
    // Returns false if the points are degenerate (e.g. all in a line).
    static bool solve(const Point* raw, const Point* logical, int n, TouchCalibration& out);

    // Sensible default for an uncalibrated ESP32-2432S028R in landscape.
    static TouchCalibration defaults();
};

// The four calibration target positions (logical px), in the order shown.
constexpr int kCalInset = 12;
constexpr Point kCalTargets[4] = {
    {kCalInset, kCalInset}, {160 - 1 - kCalInset, kCalInset},
    {160 - 1 - kCalInset, 120 - 1 - kCalInset}, {kCalInset, 120 - 1 - kCalInset}};

}  // namespace mia
