// Mia's animation frames (see assets_src/README.md) and frame selection.
#pragma once
#include <stdint.h>
#include "player.h"

namespace mia {

enum MiaFrame : uint8_t {
    kMiaRun0 = 0, kMiaRunCount = 6,
    kMiaJumpUp = 6,
    kMiaFall = 7,
    kMiaSpin0 = 8, kMiaSpinCount = 4,
    kMiaSlide0 = 12, kMiaSlideCount = 2,
    kMiaHurt = 14,
};

constexpr int kRunPxPerFrame = 6;      // run cycle advances one frame per 6 px
constexpr int kSpinTicksPerFrame = 3;

struct MiaAnim {
    int32_t runPhase = 0;   // 16.16 px into the run cycle (wraps every cycle)
    uint8_t spinTicks = 0;  // > 0 while the double-jump spin plays
    uint8_t slideTick = 0;

    void onDoubleJump() { spinTicks = kSpinCount() * kSpinTicksPerFrame; }
    static constexpr int kSpinCount() { return kMiaSpinCount; }

    // Advances by one tick at `speed` and returns the frame to draw.
    uint8_t update(const Player& p, int32_t speed, bool hurt) {
        if (hurt) return kMiaHurt;
        if (p.grounded) spinTicks = 0;
        if (spinTicks > 0) {
            const int elapsed = kMiaSpinCount * kSpinTicksPerFrame - spinTicks;
            --spinTicks;
            return (uint8_t)(kMiaSpin0 + elapsed / kSpinTicksPerFrame);
        }
        if (!p.grounded) return p.vy < 0 ? kMiaJumpUp : kMiaFall;
        if (p.sliding) {
            ++slideTick;
            return (uint8_t)(kMiaSlide0 + ((slideTick >> 2) & 1));
        }
        // Wrap to one full cycle so the 16.16 phase never overflows on long runs.
        constexpr int32_t kCycle = (int32_t)kRunPxPerFrame * kMiaRunCount << 16;
        runPhase = (runPhase + speed) % kCycle;
        return (uint8_t)(kMiaRun0 + ((runPhase >> 16) / kRunPxPerFrame) % kMiaRunCount);
    }
};

}  // namespace mia
