#include "calibration.h"
#include <math.h>

namespace mia {

Point TouchCalibration::map(int rx, int ry) const {
    const int64_t x = (int64_t)ax * rx + (int64_t)bx * ry + cx;
    const int64_t y = (int64_t)ay * rx + (int64_t)by * ry + cy;
    return Point{(int16_t)(x >> 16), (int16_t)(y >> 16)};
}

namespace {

// Solves the 3x3 system M * v = r. Returns false if singular.
bool solve3(double M[3][3], const double r[3], double v[3]) {
    const double det = M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
                       M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
                       M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
    if (fabs(det) < 1e-6) return false;
    for (int col = 0; col < 3; ++col) {
        double T[3][3];
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j) T[i][j] = (j == col) ? r[i] : M[i][j];
        const double d = T[0][0] * (T[1][1] * T[2][2] - T[1][2] * T[2][1]) -
                         T[0][1] * (T[1][0] * T[2][2] - T[1][2] * T[2][0]) +
                         T[0][2] * (T[1][0] * T[2][1] - T[1][1] * T[2][0]);
        v[col] = d / det;
    }
    return true;
}

}  // namespace

bool TouchCalibration::solve(const Point* raw, const Point* logical, int n, TouchCalibration& out) {
    if (n < 3) return false;
    // Normal equations for [rx ry 1] * [a b c]^T = target.
    double M[3][3] = {{0}}, rX[3] = {0}, rY[3] = {0};
    for (int i = 0; i < n; ++i) {
        const double row[3] = {(double)raw[i].x, (double)raw[i].y, 1.0};
        for (int a = 0; a < 3; ++a) {
            for (int b = 0; b < 3; ++b) M[a][b] += row[a] * row[b];
            rX[a] += row[a] * logical[i].x;
            rY[a] += row[a] * logical[i].y;
        }
    }
    double vx[3], vy[3];
    if (!solve3(M, rX, vx) || !solve3(M, rY, vy)) return false;
    // +0.5 px so the >>16 in map() rounds to the nearest pixel.
    out.ax = (int32_t)lround(vx[0] * 65536.0);
    out.bx = (int32_t)lround(vx[1] * 65536.0);
    out.cx = (int32_t)lround((vx[2] + 0.5) * 65536.0);
    out.ay = (int32_t)lround(vy[0] * 65536.0);
    out.by = (int32_t)lround(vy[1] * 65536.0);
    out.cy = (int32_t)lround((vy[2] + 0.5) * 65536.0);
    // Reject wildly scaled fits (e.g. the same corner tapped four times).
    const double scale = fabs(vx[0] * vy[1] - vx[1] * vy[0]);
    return scale > 1e-5 && scale < 1.0;
}

TouchCalibration TouchCalibration::defaults() {
    // Raw x ~200..3700 -> 0..159, raw y ~240..3800 -> 0..119.
    TouchCalibration c{};
    c.ax = (int32_t)(160.0 / 3500.0 * 65536.0);
    c.bx = 0;
    c.cx = (int32_t)(-200.0 * 160.0 / 3500.0 * 65536.0);
    c.ay = 0;
    c.by = (int32_t)(120.0 / 3560.0 * 65536.0);
    c.cy = (int32_t)(-240.0 * 120.0 / 3560.0 * 65536.0);
    return c;
}

}  // namespace mia
