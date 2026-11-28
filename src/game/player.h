// Mia's runner physics. Fixed 30 Hz step, 16.16 fixed point, deterministic.
// tools/fairness.py mirrors step() exactly - keep the two in sync.
#pragma once
#include <stdint.h>
#include "world.h"

namespace mia {

struct PlayerInput {
    uint8_t jumpPresses = 0;
    bool jumpHeld = false;
    bool slideHeld = false;
};

enum class StepResult : uint8_t { Ok, WallHit, Fell };

struct Player {
    int32_t y = 0;          // sprite top, 16.16 world px
    int32_t vy = 0;
    bool grounded = false;
    bool holding = false;   // jump still being held (variable height)
    bool doubleUsed = false;
    bool sliding = false;
    bool justDoubleJumped = false;
    bool justJumped = false;
    bool justLanded = false;
    uint8_t coyote = 0;
    uint8_t jumpBuffer = 0;

    int top() const { return y >> 16; }
    int boxTop() const { return top() + (sliding ? MIA_BOX_TOP_SLIDE : MIA_BOX_TOP); }
    int boxBottom() const { return top() + MIA_H; }   // exclusive

    // Puts Mia standing on a surface at world y `surfaceY`.
    void placeOnSurface(int surfaceY);

    // `xPx` is Mia's sprite-left world x for this tick (after scrolling).
    StepResult step(const TileQuery& world, int xPx, const PlayerInput& in);
};

// Topmost landable tile surface under Mia's box at x, at or below `fromY`,
// within `maxDepth` px; returns -1 if none.
int findSurfaceBelow(const TileQuery& world, int xPx, int fromY, int maxDepth);

}  // namespace mia
