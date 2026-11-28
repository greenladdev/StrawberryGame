// Physics constants shared by the game and tools/fairness.py (which parses
// the #define lines below, so keep them as plain integer literals).
// Units: 16.16 fixed-point logical pixels, per 30 Hz tick.
#pragma once

#define PHYS_ONE            65536
#define PHYS_GRAVITY        32768    // 0.5 px/tick^2
#define PHYS_JUMP_VY        458752   // 7.0 px/tick
#define PHYS_DOUBLE_JUMP_VY 393216   // 6.0 px/tick
#define PHYS_JUMP_CUT_VY    163840   // 2.5 px/tick: upward speed cap after release
#define PHYS_MAX_FALL_VY    524288   // 8.0 px/tick
#define PHYS_COYOTE_TICKS   3        // can still jump this long after leaving a ledge
#define PHYS_JUMP_BUFFER_TICKS 4     // a press this early before landing still jumps

#define PHYS_SPEED_MIN      98304    // 1.5 px/tick
#define PHYS_SPEED_MAX      229376   // 3.5 px/tick
#define PHYS_SPEED_RAMP_PX  48000    // reach max speed after 3000 m (16 px = 1 m)

#define MIA_SCREEN_X        40       // Mia's fixed sprite x on screen (1/4 across)
#define MIA_W               16
#define MIA_H               24
#define MIA_BOX_X           5        // hurt/collision box, excludes the pigtail (cols 0-3)
#define MIA_BOX_W           8
#define MIA_BOX_TOP         2        // standing
#define MIA_BOX_TOP_SLIDE   13       // sliding: half height
#define WORLD_ROWS          7
#define TILE                16
#define PX_PER_METRE        16

// Entities placed from chunk cells. Offsets are relative to the cell's
// top-left (col*16, row*16). Box = hurt/pickup rectangle relative to sprite.
#define ENT_SLUG_Y      8
#define ENT_SLUG_BOX_X  2
#define ENT_SLUG_BOX_Y  3
#define ENT_SLUG_BOX_W  12
#define ENT_SLUG_BOX_H  5
#define ENT_BRAMBLE_Y      0
#define ENT_BRAMBLE_BOX_X  2
#define ENT_BRAMBLE_BOX_Y  3
#define ENT_BRAMBLE_BOX_W  12
#define ENT_BRAMBLE_BOX_H  13
#define ENT_PUDDLE_Y      10
#define ENT_PUDDLE_BOX_X  3
#define ENT_PUDDLE_BOX_Y  2
#define ENT_PUDDLE_BOX_W  10
#define ENT_PUDDLE_BOX_H  4
#define ENT_BIRD_Y      7
#define ENT_BIRD_BOX_X  2
#define ENT_BIRD_BOX_Y  3
#define ENT_BIRD_BOX_W  12
#define ENT_BIRD_BOX_H  6
#define ENT_BIRD_BOB    2        // +/- px vertical bob
#define ENT_PICKUP_X    4
#define ENT_PICKUP_Y    4
#define ENT_PICKUP_SIZE 8
#define ENT_PICKUP_GROW 3        // pickup box is this much bigger on every side
