#pragma once
#include <stdint.h>
#include "physics_constants.h"

namespace mia {

// Scroll speed (16.16 px/tick) for a distance travelled in px.
// Mirrors fairness.speed_at().
inline int32_t speedAt(int distancePx) {
    int64_t d = distancePx < 0 ? 0 : distancePx;
    if (d > PHYS_SPEED_RAMP_PX) d = PHYS_SPEED_RAMP_PX;
    return (int32_t)(PHYS_SPEED_MIN + (int64_t)(PHYS_SPEED_MAX - PHYS_SPEED_MIN) * d / PHYS_SPEED_RAMP_PX);
}

constexpr int kSettingMetres = 1000;
constexpr int kSettingCount = 4;          // garden, field, greenhouse, sunset
constexpr int kSettingFadeTicks = 30;     // 1 s

inline int settingForMetres(int metres) { return (metres / kSettingMetres) % kSettingCount; }

}  // namespace mia
