#include "player.h"

namespace mia {
namespace {

int boxCol0(int xPx) { return floorDiv(xPx + MIA_BOX_X, TILE); }
int boxCol1(int xPx) { return floorDiv(xPx + MIA_BOX_X + MIA_BOX_W - 1, TILE); }

// Any solid tile overlapping rows [y0, y1) at Mia's box columns?
bool solidInRows(const TileQuery& w, int xPx, int y0, int y1) {
    if (y1 <= y0) return false;
    const int r0 = floorDiv(y0, TILE), r1 = floorDiv(y1 - 1, TILE);
    for (int c = boxCol0(xPx); c <= boxCol1(xPx); ++c)
        for (int r = r0; r <= r1; ++r)
            if (tileSolid(w.tile(c, r))) return true;
    return false;
}

// Is there a landable surface exactly at world y `feet` under the box?
bool supportedAt(const TileQuery& w, int xPx, int feet) {
    if (feet % TILE) return false;
    const int r = feet / TILE;
    for (int c = boxCol0(xPx); c <= boxCol1(xPx); ++c)
        if (tileLandable(w.tile(c, r)) && !tileLandable(w.tile(c, r - 1))) return true;
    return false;
}

}  // namespace

int findSurfaceBelow(const TileQuery& w, int xPx, int fromY, int maxDepth) {
    int start = floorDiv(fromY + TILE - 1, TILE) * TILE;
    for (int s = start; s <= fromY + maxDepth; s += TILE) {
        if (s / TILE >= WORLD_ROWS) break;
        if (supportedAt(w, xPx, s)) return s;
    }
    return -1;
}

void Player::placeOnSurface(int surfaceY) {
    y = (surfaceY - MIA_H) << 16;
    vy = 0;
    grounded = true;
    holding = doubleUsed = sliding = false;
    coyote = jumpBuffer = 0;
}

StepResult Player::step(const TileQuery& w, int xPx, const PlayerInput& in) {
    justJumped = justDoubleJumped = justLanded = false;

    // 1. Walls: a solid tile in front of the body (above the feet).
    if (solidInRows(w, xPx, boxTop(), boxBottom())) return StepResult::WallHit;

    // 2. Lost footing (ran off a ledge)?
    if (grounded && !supportedAt(w, xPx, boxBottom())) {
        grounded = false;
        coyote = PHYS_COYOTE_TICKS;
    }

    // 3. Jumps. Up to two presses per tick (jump + double jump).
    int presses = in.jumpPresses;
    if (presses == 0 && jumpBuffer > 0 && grounded) presses = 1;   // buffered press
    for (int i = 0; i < presses && i < 2; ++i) {
        if (grounded || coyote > 0) {
            vy = -PHYS_JUMP_VY;
            grounded = false;
            coyote = 0;
            holding = true;
            doubleUsed = false;
            justJumped = true;
            jumpBuffer = 0;
        } else if (!doubleUsed) {
            vy = -PHYS_DOUBLE_JUMP_VY;
            doubleUsed = true;
            holding = true;
            justDoubleJumped = true;
            jumpBuffer = 0;
        } else {
            jumpBuffer = PHYS_JUMP_BUFFER_TICKS;   // remember it for landing
        }
    }

    // 4. Variable jump height: releasing caps the upward speed.
    if (holding && (!in.jumpHeld || vy >= 0)) {
        holding = false;
        if (vy < -PHYS_JUMP_CUT_VY) vy = -PHYS_JUMP_CUT_VY;
    }

    // 5. Slide (ground only).
    sliding = grounded && in.slideHeld;

    // 6. Airborne motion.
    if (!grounded) {
        if (coyote > 0) --coyote;
        if (jumpBuffer > 0 && presses == 0) --jumpBuffer;
        vy += PHYS_GRAVITY;
        if (vy > PHYS_MAX_FALL_VY) vy = PHYS_MAX_FALL_VY;
        const int32_t newY = y + vy;
        const int oldFeet = top() + MIA_H;
        const int newFeet = (newY >> 16) + MIA_H;
        if (vy > 0) {
            // Land on the first surface crossed.
            int landed = -1;
            for (int s = floorDiv(oldFeet + TILE - 1, TILE) * TILE; s <= newFeet; s += TILE) {
                if (supportedAt(w, xPx, s)) { landed = s; break; }
            }
            if (landed >= 0) {
                y = (landed - MIA_H) << 16;
                vy = 0;
                grounded = true;
                holding = false;
                doubleUsed = false;
                justLanded = true;
            } else {
                y = newY;
            }
        } else {
            // Rising: bonk on solid tiles (platforms are one-way).
            const int newHead = (newY >> 16) + MIA_BOX_TOP;
            if (solidInRows(w, xPx, newHead, top() + MIA_BOX_TOP)) {
                const int ceiling = (floorDiv(newHead, TILE) + 1) * TILE;
                y = (ceiling - MIA_BOX_TOP) << 16;
                vy = 0;
                holding = false;
            } else {
                y = newY;
            }
        }
    }

    if (top() > WORLD_ROWS * TILE) return StepResult::Fell;
    return StepResult::Ok;
}

}  // namespace mia
