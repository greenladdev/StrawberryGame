#!/usr/bin/env python3
"""Fairness checker for level chunks.

Simulates Mia with exactly the same integer physics as src/game/player.cpp
and searches over every input sequence (jump / hold / release / double jump /
slide) to prove a chunk can be crossed without losing a life.

Used by tools/chunk2c.py at build time; can also be run on its own:
    python3 tools/fairness.py            # checks every chunk, prints a report
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONST_H = os.path.join(ROOT, "src", "game", "physics_constants.h")


def load_constants(path=CONST_H):
    c = {}
    with open(path) as f:
        for line in f:
            m = re.match(r"\s*#define\s+(\w+)\s+(-?\d+)", line)
            if m:
                c[m.group(1)] = int(m.group(2))
    return c


K = load_constants()
TILE = K["TILE"]
ROWS = K["WORLD_ROWS"]

# Tile kinds used by the checker (chunk2c maps ASCII to these).
EMPTY, SOLID, ONEWAY = 0, 1, 2


def floordiv(a, b):
    return a // b   # Python floors, matching mia::floorDiv


def speed_at(distance_px):
    d = min(max(distance_px, 0), K["PHYS_SPEED_RAMP_PX"])
    return K["PHYS_SPEED_MIN"] + (K["PHYS_SPEED_MAX"] - K["PHYS_SPEED_MIN"]) * d // K["PHYS_SPEED_RAMP_PX"]


def tier_min_speed(tier):
    """Slowest speed at which a chunk of this tier can appear (tiers unlock every 500 m)."""
    return speed_at(max(0, tier - 1) * 500 * K["PX_PER_METRE"])


class World:
    """Tile grid with columns [0, width). Columns outside use the padding heights."""

    def __init__(self, kinds, left_height, right_height, hazards):
        self.kinds = kinds              # kinds[row][col]
        self.width = len(kinds[0])
        self.left_h = left_height
        self.right_h = right_height
        self.hazards = hazards          # list of (type, col, row)
        self.boxes = [hazard_box(t, c, r) for (t, c, r) in hazards if t not in INSECTS]
        self.insects = [(t, c, r) for (t, c, r) in hazards if t in INSECTS]
        self._cache = {}

    def kind(self, col, row):
        key = (col, row)
        v = self._cache.get(key)
        if v is None:
            v = self._cache[key] = self._kind(col, row)
        return v

    def _kind(self, col, row):
        if row < 0 or row >= ROWS:
            return EMPTY
        if col < 0:
            return SOLID if row >= ROWS - self.left_h else EMPTY
        if col >= self.width:
            return SOLID if row >= ROWS - self.right_h else EMPTY
        return self.kinds[row][col]


def hazard_box(t, col, row):
    x, y = col * TILE, row * TILE
    if t == "slug":
        y += K["ENT_SLUG_Y"]
        return (x + K["ENT_SLUG_BOX_X"], y + K["ENT_SLUG_BOX_Y"], K["ENT_SLUG_BOX_W"], K["ENT_SLUG_BOX_H"])
    if t == "bramble":
        y += K["ENT_BRAMBLE_Y"]
        return (x + K["ENT_BRAMBLE_BOX_X"], y + K["ENT_BRAMBLE_BOX_Y"], K["ENT_BRAMBLE_BOX_W"], K["ENT_BRAMBLE_BOX_H"])
    if t == "puddle":
        y += K["ENT_PUDDLE_Y"]
        return (x + K["ENT_PUDDLE_BOX_X"], y + K["ENT_PUDDLE_BOX_Y"], K["ENT_PUDDLE_BOX_W"], K["ENT_PUDDLE_BOX_H"])
    if t == "bird":
        # Worst case over the bob: grow the box by the bob amplitude both ways.
        y += K["ENT_BIRD_Y"]
        b = K["ENT_BIRD_BOB"]
        return (x + K["ENT_BIRD_BOX_X"], y + K["ENT_BIRD_BOX_Y"] - b, K["ENT_BIRD_BOX_W"], K["ENT_BIRD_BOX_H"] + 2 * b)
    if t == "vine":
        bottom = y + K["ENT_VINE_BOTTOM"]
        return (x + K["ENT_VINE_BOX_X"], K["ENT_VINE_BOX_TOP"], K["ENT_VINE_BOX_W"], bottom - K["ENT_VINE_BOX_TOP"])
    raise ValueError(t)


# --------------------------------------------------------------------------
# Moving insects (mirror of mia::moveInsect in entities.cpp)
# --------------------------------------------------------------------------
INSECTS = ("beetle", "bee", "dragonfly")
# Tiles an insect's path covers to the left of its home cell (chunk2c checks
# they stay inside the chunk and clear of tiles).
INSECT_RANGE_COLS = {
    "beetle": -(-K["ENT_BEETLE_RANGE"] // TILE),
    "dragonfly": -(-K["ENT_DRAGONFLY_RANGE"] // TILE),
    "bee": 0,
}
# In the game the scroll speed creeps up while an insect is in view, so its
# timing can drift slightly from this constant-speed replay: pad its box.
INSECT_MARGIN = 1


def bee_rise(t):
    half = K["ENT_BEE_PERIOD"] // 2
    p = t % K["ENT_BEE_PERIOD"]
    tri = p if p < half else K["ENT_BEE_PERIOD"] - p
    # C++ integer division truncates towards zero; the clamp hides the difference
    r = int((tri - K["ENT_BEE_DWELL"]) * K["ENT_BEE_RISE"] / (half - 2 * K["ENT_BEE_DWELL"]))
    return max(0, min(K["ENT_BEE_RISE"], r))


def insect_box(t, col, row, mt):
    """Hurt box `mt` ticks after the insect started moving (mt < 0: not yet)."""
    x, y = col * TILE, row * TILE
    m = INSECT_MARGIN
    if t == "beetle":
        if mt >= 0:
            x -= min((mt * K["ENT_BEETLE_VX"]) >> 16, K["ENT_BEETLE_RANGE"])
        y += K["ENT_BEETLE_Y"]
        box = (K["ENT_BEETLE_BOX_X"], K["ENT_BEETLE_BOX_Y"], K["ENT_BEETLE_BOX_W"], K["ENT_BEETLE_BOX_H"])
    elif t == "dragonfly":
        if mt >= 0:
            x -= min((mt * K["ENT_DRAGONFLY_VX"]) >> 16, K["ENT_DRAGONFLY_RANGE"])
        y += K["ENT_DRAGONFLY_Y"]
        box = (K["ENT_DRAGONFLY_BOX_X"], K["ENT_DRAGONFLY_BOX_Y"], K["ENT_DRAGONFLY_BOX_W"], K["ENT_DRAGONFLY_BOX_H"])
    elif t == "bee":
        y += K["ENT_BEE_Y"] - (bee_rise(mt) if mt >= 0 else 0)
        box = (K["ENT_BEE_BOX_X"], K["ENT_BEE_BOX_Y"], K["ENT_BEE_BOX_W"], K["ENT_BEE_BOX_H"])
    else:
        raise ValueError(t)
    bx, by, bw, bh = box
    return (x + bx - m, y + by - m, bw + 2 * m, bh + 2 * m)


def trigger_tick(col, x0_fixed, speed):
    """First tick (possibly negative: before the search starts) on which Mia's
    x at that tick, (x0_fixed + speed * (tick + 1)) >> 16, is within trigger
    range of the insect's home x."""
    home = col * TILE

    def on(k):
        return home - ((x0_fixed + speed * (k + 1)) >> 16) <= K["ENT_MOVE_TRIGGER"]

    k = 0
    if on(0):
        while on(k - 1):
            k -= 1
    else:
        while not on(k):
            k += 1
    return k


# --------------------------------------------------------------------------
# Physics mirror of mia::Player::step (keep in sync with player.cpp)
# --------------------------------------------------------------------------
def solid(k):
    return k == SOLID


def landable(k):
    return k in (SOLID, ONEWAY)


def box_cols(w, x):
    return range(floordiv(x + K["MIA_BOX_X"], TILE), floordiv(x + K["MIA_BOX_X"] + K["MIA_BOX_W"] - 1, TILE) + 1)


def solid_in_rows(w, x, y0, y1):
    if y1 <= y0:
        return False
    r0, r1 = floordiv(y0, TILE), floordiv(y1 - 1, TILE)
    for c in box_cols(w, x):
        for r in range(r0, r1 + 1):
            if solid(w.kind(c, r)):
                return True
    return False


def supported_at(w, x, feet):
    if feet % TILE:
        return False
    r = feet // TILE
    for c in box_cols(w, x):
        if landable(w.kind(c, r)) and not landable(w.kind(c, r - 1)):
            return True
    return False


# State tuple: (y, vy, grounded, holding, double_used, sliding, coyote)
def step(w, x, s, presses, held, slide):
    y, vy, grounded, holding, double_used, sliding, coyote = s
    top = y >> 16
    box_top = top + (K["MIA_BOX_TOP_SLIDE"] if sliding else K["MIA_BOX_TOP"])
    if solid_in_rows(w, x, box_top, top + K["MIA_H"]):
        return None   # wall
    if grounded and not supported_at(w, x, top + K["MIA_H"]):
        grounded = False
        coyote = K["PHYS_COYOTE_TICKS"]
    for _ in range(min(presses, 2)):
        if grounded or coyote > 0:
            vy = -K["PHYS_JUMP_VY"]
            grounded = False
            coyote = 0
            holding = True
            double_used = False
        elif not double_used:
            vy = -K["PHYS_DOUBLE_JUMP_VY"]
            double_used = True
            holding = True
    if holding and ((not held) or vy >= 0):
        holding = False
        if vy < -K["PHYS_JUMP_CUT_VY"]:
            vy = -K["PHYS_JUMP_CUT_VY"]
    sliding = grounded and slide
    if not grounded:
        if coyote > 0:
            coyote -= 1
        vy += K["PHYS_GRAVITY"]
        if vy > K["PHYS_MAX_FALL_VY"]:
            vy = K["PHYS_MAX_FALL_VY"]
        new_y = y + vy
        old_feet = top + K["MIA_H"]
        new_feet = (new_y >> 16) + K["MIA_H"]
        if vy > 0:
            landed = None
            s0 = floordiv(old_feet + TILE - 1, TILE) * TILE
            for surf in range(s0, new_feet + 1, TILE):
                if supported_at(w, x, surf):
                    landed = surf
                    break
            if landed is not None:
                y = (landed - K["MIA_H"]) << 16
                vy = 0
                grounded = True
                holding = False
                double_used = False
            else:
                y = new_y
        else:
            new_head = (new_y >> 16) + K["MIA_BOX_TOP"]
            if solid_in_rows(w, x, new_head, top + K["MIA_BOX_TOP"]):
                ceiling = (floordiv(new_head, TILE) + 1) * TILE
                y = (ceiling - K["MIA_BOX_TOP"]) << 16
                vy = 0
                holding = False
            else:
                y = new_y
    if (y >> 16) > ROWS * TILE:
        return None   # fell
    return (y, vy, grounded, holding, double_used, sliding, coyote)


def hurt(w, x, s, extra=()):
    y, sliding = s[0], s[5]
    top = y >> 16
    bx = x + K["MIA_BOX_X"]
    by = top + (K["MIA_BOX_TOP_SLIDE"] if sliding else K["MIA_BOX_TOP"])
    bw, bh = K["MIA_BOX_W"], top + K["MIA_H"] - by
    for (hx, hy, hw, hh) in (*w.boxes, *extra):
        if bx < hx + hw and hx < bx + bw and by < hy + hh and hy < by + bh:
            return True
    return False


ACTIONS = [
    # (presses, held, slide)
    (0, False, False),
    (0, True, False),
    (1, True, False),
    (1, False, False),
    (0, False, True),
]


def passable(w, speed, start_col=-2, max_states=800, granularity=2, phase=0):
    """Breadth-first search over ticks. Returns (ok, reason).

    Inputs may only change every `granularity` ticks (presses happen on the
    first tick of a window; hold/slide last the whole window). Needing
    frame-perfect timing is unfair to a human anyway, so this is both faster
    and stricter than searching every tick.
    """
    surface = (ROWS - w.left_h) * TILE
    x_fixed = (start_col * TILE - K["MIA_BOX_X"] + phase) << 16
    start = ((surface - K["MIA_H"]) << 16, 0, True, False, False, False, 0)
    frontier = {(start, None)}
    goal_x = (w.width + 1) * TILE
    tick = 0
    furthest = start_col * TILE
    triggers = [trigger_tick(c, x_fixed, speed) for (_, c, _) in w.insects]
    while frontier:
        x_fixed += speed
        x = x_fixed >> 16
        if x >= goal_x:
            return True, ""
        moving = [insect_box(t, c, r, tick - k) for (t, c, r), k in zip(w.insects, triggers)]
        new_window = (tick % granularity) == 0
        nxt = set()
        for (s, act) in frontier:
            if new_window:
                choices = ACTIONS
            else:
                choices = ((0, act[1], act[2]),)
            for a in choices:
                p, held, slide = a
                if new_window:
                    if p == 0 and held and not s[3]:
                        continue   # 'held' only matters while a jump is being held
                    if slide and not s[2]:
                        continue
                ns = step(w, x, s, p, held, slide)
                if ns is None or hurt(w, x, ns, moving):
                    continue
                nxt.add((ns, a))
        if len(nxt) > max_states:
            # Sample evenly, but always keep the grounded states too: there are
            # only a handful, and sliding under a vine depends on them.
            ordered = sorted(nxt, key=lambda e: (e[0][0], e[0][1], e[0][2:]))
            stride = len(ordered) / max_states
            nxt = {ordered[int(i * stride)] for i in range(max_states)} | {e for e in nxt if e[0][2]}
        frontier = nxt
        if frontier:
            furthest = x
        tick += 1
    col = floordiv(furthest + K["MIA_BOX_X"] + K["MIA_BOX_W"], TILE)
    return False, f"no safe route past column {col}"


def check_speeds(w, tier):
    lo = tier_min_speed(tier)
    hi = K["PHYS_SPEED_MAX"]
    # Mia can reach a chunk at any sub-tile offset, which shifts every timing
    # window, so check two offsets half a tile apart at each speed.
    for sp in sorted({lo, (lo + hi) // 2, hi}):
        for phase in (0, TILE // 2):
            ok, why = passable(w, sp, phase=phase)
            if not ok:
                return False, f"{why} at {sp / 65536:.2f} px/tick (offset {phase} px)"
    return True, ""


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import chunk2c
    chunks = chunk2c.load_all()
    bad = 0
    for ch in chunks:
        ok, why = check_speeds(ch.world(), ch.tier)
        print(f"{'ok ' if ok else 'BAD'} {ch.name:24s} tier {ch.tier}  {why}")
        bad += not ok
    sys.exit(1 if bad else 0)
