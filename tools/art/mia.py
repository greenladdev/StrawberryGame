"""Mia, the hero: 15 frames of 32x48 at screen resolution (palette bank 1).

She is built from hand-drawn parts (head, pigtail, torso, skirt, arms, legs)
so every frame stays on model. '.' is transparent and the hex digits are
colours 1-15 of bank 1:

  1-3 hair light/mid/dark     4-6 skin light/mid/shade
  7-a dress light/mid/dark/deep (a is also the mouth)
  b shoes   c eyes   d eye highlight / white socks and collar
  e blush   f outline

Light comes from the top left. Parts carry no outer outline: after a frame is
composed, an outline pass draws colour 15 around the whole silhouette, and
parts in front get a 1 px outline where they cross parts behind them.

Frame order matches src/game/anim.h. She faces right; the hurtbox ignores
columns 0-7 (the pigtail side), and her shoes stand on row 46 so the outline
under them (row 47, the frame's last row) sits on the grass: the player's
bottom is the tile's top row, which the ground tiles fill with grass.
"""
from .common import blank, flip, grid as _grid

_LEGEND = {c: i for i, c in enumerate(".123456789abcdef")}
OUTLINE = 15
W, H = 32, 48


def _g(text, w, h):
    return _grid(text, _LEGEND, w, h)


def _remap(g, mapping):
    return [[mapping.get(v, v) for v in row] for row in g]


# Parts on the far side of the body are drawn a shade darker.
_FAR = {4: 5, 5: 6, 13: 7, 10: 11}

# --------------------------------------------------------------------------
# Head: three-quarter view facing right. Fringe in clumps, ear, big eye.
# --------------------------------------------------------------------------
HEAD = _g("""
.......222222.......
.....2222222222.....
....221111222222....
...21111111122223...
..2211222211112233..
..2222222222222333..
.222222222222222333.
.222222222232232233.
.222222222223233234.
.222222333235355355.
.2222223553444cc555.
.2222233562445dc556.
.2222333663455cc5555
.22233365555ee55556.
..33365555555555b56.
...366555555555556..
.....665555555566...
........6666666.....
""", 20, 18)

# Eye squeezed shut in an X for the hurt frame (replaces the 2x3 eye).
HURT_EYE = _g("""
c.c
.c.
c.c
""", 3, 3)

# --------------------------------------------------------------------------
# Pigtail: 10x16, always in frame columns 1-9 (column 0 is for the outline).
# The hair tie (9) is where it leaves the head.
# --------------------------------------------------------------------------
PIGTAIL = {
    "down": _g("""
..........
..........
..........
..........
..........
..........
.......992
.....11a92
....11222.
...112223.
...122233.
...12223..
...12233..
...1233...
...2233...
....23....
""", 10, 16),
    "mid": _g("""
..........
..........
..........
..........
..........
..........
.......992
.....11a92
....11222.
...112223.
..1122233.
..122233..
..12233...
..2233....
...3......
..........
""", 10, 16),
    "up": _g("""
..........
..........
.11.......
.1112.....
..12222...
..122223..
...2223992
....333a92
..........
..........
..........
..........
..........
..........
..........
..........
""", 10, 16),
    "flip": _g("""
..........
....11....
....112...
....1122..
.....1223.
.....1223.
......2992
.......a92
..........
..........
..........
..........
..........
..........
..........
..........
""", 10, 16),
}

# --------------------------------------------------------------------------
# Torso: slim bodice with a white collar, the far puffed sleeve and a sash.
# The near sleeve is a separate part so it covers the top of the near arm.
# --------------------------------------------------------------------------
TORSO = _g("""
.....556....
...7ddd8d...
..778888899.
..78888889..
...788889...
...788899...
...9aaaa9...
...788899...
""", 12, 8)

SLEEVE = _g("""
.788
7889
899a
""", 4, 3)

# --------------------------------------------------------------------------
# Skirt: slim A-line, 8-10 px at the waist, at most 14 px at the hem.
# The waist is always columns 3-10 so the skirt hangs from the sash.
# --------------------------------------------------------------------------
SKIRT = {
    "still": _g("""
...78888899...
..7788888999..
..7888898899..
.778888989999.
.778888989899.
77888899889999
77888998899999
7aaaaaaaaaaaaa
""", 14, 8),
    "swish_l": _g("""
...78888899...
..7788888999..
..7888898899..
.77888898999..
.778888989999.
7788889989999.
7788899889999.
7aaaaaaaaaaaa.
""", 14, 8),
    "swish_r": _g("""
...78888899...
..7788888999..
..7888898899..
..78888989999.
..778889898999
.7788899889999
.7888998899999
.aaaaaaaaaaaaa
""", 14, 8),
}

# --------------------------------------------------------------------------
# Arms: (grid, shoulder column, shoulder row). Drawn from the shoulder.
# --------------------------------------------------------------------------
ARM = {
    "swing_f": (_g("""
45......
456.....
.456....
.4564455
..566655
""", 8, 5), 0, 0),
    "swing_b": (_g("""
.....45
....456
...456.
..456..
.456...
4556...
55.....
""", 7, 7), 5, 0),
    "up": (_g("""
.........55
........455
.......456.
.....4456..
...44566...
.44566.....
4566.......
56.........
""", 11, 8), 0, 6),
    "out": (_g("""
........55
.....44455
..4445566.
4455666...
566.......
""", 10, 5), 0, 3),
}

# --------------------------------------------------------------------------
# Legs: one leg per grid, (grid, hip column). The hip is 3 px wide at row 0.
# Shoes (b, highlight a) end on row 11; white socks (d, shade 7).
# --------------------------------------------------------------------------
LEG = {
    "stand": (_g("""
....456.....
....456.....
....456.....
....456.....
....456.....
....456.....
....456.....
....456.....
....dd7.....
....dd7.....
....abbb....
....bbbbb...
""", 12, 12), 4),
    "fwd": (_g("""
....456.....
....456.....
.....456....
.....456....
......456...
......456...
.......456..
.......456..
.......dd7..
........dd7.
........abbb
.......bbbb.
""", 12, 12), 4),
    "back": (_g("""
.......456..
.......456..
......456...
......456...
.....456....
.....456....
....456.....
....456.....
...dd7......
..dd7.......
..abb.......
...bbbb.....
""", 12, 12), 7),
    "bent": (_g("""
....456.....
....456.....
.....456....
.....456....
.....456....
....456.....
....456.....
...456......
...dd7......
...dd7......
...abbb.....
...bbbbb....
""", 12, 12), 4),
    "kick": (_g("""
......456...
......456...
.....456....
.....456....
....4566....
ab.44556....
bbdd5566....
bb..........
............
............
............
............
""", 12, 12), 6),
    "knee": (_g("""
....456.....
....45555...
.....4455556
........4566
.........456
.........456
........456.
........dd7.
.......abbb.
.......bbbbb
............
............
""", 12, 12), 4),
    "dangle": (_g("""
....456.....
....456.....
....456.....
.....456....
.....456....
.....456....
.....456....
.....dd7....
.....dd7....
.....abb....
.....bbbb...
............
""", 12, 12), 4),
}

# name: (near leg, far leg). Mirrored poses swap the legs.
LEGS = {
    "contact": ("fwd", "back"),
    "down": ("bent", "kick"),
    "pass": ("stand", "knee"),
    "jump": ("knee", "kick"),
    "fall": ("dangle", "fwd"),
    "hurt": ("knee", "fwd"),
}

# Layout of a standing frame at bob 0 (top-left of each part in the frame).
HEAD_AT = (7, 3)
PIG_AT = (0, 1)
TORSO_AT = (11, 20)
SKIRT_AT = (10, 28)
HIP_Y = 35
NEAR_HIP, FAR_HIP = 16, 14
NEAR_SHOULDER, FAR_SHOULDER = (18, 23), (14, 23)
EYE_AT = (14, 9)       # top-left of the eye inside HEAD


def _paste(dst, src, ox, oy, sep=True):
    """Pastes src's non-zero pixels; with sep, parts already drawn get an
    outline where src covers them, so overlapping parts stay readable."""
    if sep:
        for y, row in enumerate(src):
            for x, v in enumerate(row):
                if not v:
                    continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    sx, sy = x + dx, y + dy
                    if 0 <= sy < len(src) and 0 <= sx < len(src[0]) and src[sy][sx]:
                        continue
                    fx, fy = ox + sx, oy + sy
                    if 0 <= fy < len(dst) and 0 <= fx < len(dst[0]) and dst[fy][fx]:
                        dst[fy][fx] = OUTLINE
    for y, row in enumerate(src):
        for x, v in enumerate(row):
            if v and 0 <= oy + y < len(dst) and 0 <= ox + x < len(dst[0]):
                dst[oy + y][ox + x] = v


def _outline(g):
    out = [r[:] for r in g]
    for y in range(len(g)):
        for x in range(len(g[0])):
            if g[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                xx, yy = x + dx, y + dy
                if 0 <= yy < len(g) and 0 <= xx < len(g[0]) and g[yy][xx]:
                    out[y][x] = OUTLINE
                    break
    return out


def _arm(dst, pose, shoulder, far):
    g, ax, ay = ARM[pose]
    if far:
        g = _remap(g, _FAR)
    _paste(dst, g, shoulder[0] - ax, shoulder[1] - ay, sep=not far)


def _leg(dst, pose, hip_x, hip_y, far, stretch=0):
    """stretch repeats the thigh row so the hip follows a raised body while
    the foot stays where the pose puts it."""
    g, hx = LEG[pose]
    g = [g[0]] * stretch + g
    if far:
        g = _remap(g, _FAR)
    _paste(dst, g, hip_x - hx, hip_y - stretch)


def _head(hurt=False):
    h = [r[:] for r in HEAD]
    if hurt:
        ex, ey = EYE_AT
        for y in range(3):
            for x in range(3):
                h[ey + y][ex + x] = HURT_EYE[y][x] or (5 if x < 2 else h[ey + y][ex + x])
    return h


def _body(legs, arms, skirt, bob, mirrored=False, hurt=False):
    """Everything but the pigtail. bob lifts the upper body; legs stay put."""
    # Mirrored poses keep each leg's place and swap which leg is in front.
    near, far = LEGS[legs]
    near_x, far_x = NEAR_HIP, FAR_HIP
    if mirrored:
        near, far, near_x, far_x = far, near, far_x, near_x
    g = blank(W, H)
    up = -bob
    _arm(g, arms[1], (FAR_SHOULDER[0], FAR_SHOULDER[1] + up), far=True)
    _leg(g, far, far_x, HIP_Y, far=True, stretch=bob)
    _leg(g, near, near_x, HIP_Y, far=False, stretch=bob)
    _paste(g, SKIRT[skirt], SKIRT_AT[0], SKIRT_AT[1] + up)
    _paste(g, TORSO, TORSO_AT[0], TORSO_AT[1] + up, sep=False)
    _paste(g, _head(hurt), HEAD_AT[0], HEAD_AT[1] + up)
    _arm(g, arms[0], (NEAR_SHOULDER[0], NEAR_SHOULDER[1] + up), far=False)
    _paste(g, SLEEVE, NEAR_SHOULDER[0] - 1, NEAR_SHOULDER[1] - 2 + up)
    return g


def _frame(pigtail, legs, arms, skirt, bob=0, mirrored=False, hurt=False):
    body = _body(legs, arms, skirt, bob, mirrored, hurt)
    g = blank(W, H)
    _paste(g, PIGTAIL[pigtail], PIG_AT[0], PIG_AT[1] - bob, sep=False)
    _paste(g, body, 0, 0)
    return _outline(g)


def _spin_mirror(pigtail, legs, arms, skirt):
    """Facing left mid-spin: the body flips around its own centre line, the
    pigtail stays on the left."""
    body = _body(legs, arms, skirt, 0)
    flipped = flip(body)
    shift = W - 2 * 17     # keep the body's centre (column 17) in place
    moved = blank(W, H)
    _paste(moved, flipped, -shift, 0, sep=False)
    g = blank(W, H)
    _paste(g, PIGTAIL[pigtail], PIG_AT[0], PIG_AT[1], sep=False)
    _paste(g, moved, 0, 0)
    return _outline(g)


# Sitting back on the ground with the legs forward (rows 38-46 of the frame;
# the head sits on top). The slide hurtbox is low, so all of the slide frames
# stay in the bottom 24 rows.
SLIDE_BODY = _g("""
...................7889.........
.................77888999.......
.............778888889a455......
............7788888899a56655.bb.
............77888888899a.....bbb
............77888888999a4455dbbb
............7788888999aa5666d7bb
.............aaaaaaaaaaa.66677bb
""", 32, 8)

DUST = _g("""
.dd....
dddd...
.dd.dd.
...dddd
""", 7, 4)


def _slide(dust=False):
    g = blank(W, H)
    _paste(g, PIGTAIL["up"], 0, 24, sep=False)
    _paste(g, SLIDE_BODY, 0, 39)
    _paste(g, HEAD, 3, 25)
    if dust:
        _paste(g, DUST, 5, 42, sep=False)
    return _outline(g)


def mia_frames():
    run = [
        _frame("down", "contact", ("swing_f", "swing_b"), "still", 0),
        _frame("mid", "down", ("out", "swing_b"), "swish_l", 1),
        _frame("up", "pass", ("swing_b", "swing_f"), "swish_r", 2),
        _frame("mid", "contact", ("swing_b", "swing_f"), "still", 0, mirrored=True),
        _frame("down", "down", ("swing_f", "out"), "swish_l", 1, mirrored=True),
        _frame("up", "pass", ("swing_f", "swing_b"), "swish_r", 2, mirrored=True),
    ]
    jump = _frame("down", "jump", ("up", "up"), "swish_l")
    fall = _frame("flip", "fall", ("out", "out"), "swish_r")
    spin = [
        _frame("mid", "jump", ("out", "out"), "swish_l"),
        _spin_mirror("up", "jump", ("out", "out"), "swish_r"),
        _frame("flip", "jump", ("out", "out"), "swish_l"),
        _spin_mirror("down", "jump", ("out", "out"), "swish_r"),
    ]
    hurt = _frame("flip", "hurt", ("up", "up"), "swish_r", hurt=True)
    return run + [jump, fall] + spin + [_slide(), _slide(dust=True), hurt]
