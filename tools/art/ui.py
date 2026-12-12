"""The UI kit (palette bank 12): paper cards, glossy buttons, icons, the
wooden top bar and the calibration target.

Bank 12 colours: 1-3 paper light/mid/shade, 4 paper edge, 5-7 red
light/mid/dark, 8 gloss highlight, 9-11 wood light/mid/dark, 12-13 leaf
dark/light, 14 gold, 15 outline. Light comes from the top left.

ASCII drawings use '.' for transparent and the hex digits 1-9, a-f for
colours 1-15, as in objects.py. Shapes that must tile (card edges, button
middles, the top bar) are built by code so their rows and columns line up.
"""
import math

from .common import blank, grid as _grid, paste

_LEGEND = {c: i for i, c in enumerate(".123456789abcdef")}

OUT = 15
PAPER_L, PAPER, PAPER_SH, PAPER_EDGE = 1, 2, 3, 4
RED_L, RED, RED_D, GLOSS = 5, 6, 7, 8
WOOD_L, WOOD, WOOD_D = 9, 10, 11
LEAF_D, LEAF_L = 12, 13
GOLD = 14


def _g(text, w, h):
    return _grid(text, _LEGEND, w, h)


def _remap(g, mapping):
    return [[mapping.get(v, v) for v in row] for row in g]


def _crop(g, x, y, w, h):
    return [row[x:x + w] for row in g[y:y + h]]


# 3 px rounded corner: the first opaque column of each of the top rows.
_CORNER = [3, 1, 1]


def _rounded_mask(w, h):
    m = [[True] * w for _ in range(h)]
    for i, first in enumerate(_CORNER):
        for x in range(first):
            for yy in (i, h - 1 - i):
                m[yy][x] = False
                m[yy][w - 1 - x] = False
    return m


def _layers(mask):
    """Distance (4-connected steps) of every opaque pixel from the outside."""
    h, w = len(mask), len(mask[0])
    inf = 99
    d = [[inf if mask[y][x] else -1 for x in range(w)] for y in range(h)]
    frontier = []
    for y in range(h):
        for x in range(w):
            if not mask[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if not (0 <= nx < w and 0 <= ny < h) or not mask[ny][nx]:
                    d[y][x] = 0
                    frontier.append((x, y))
                    break
    while frontier:
        nxt = []
        for x, y in frontier:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h and d[ny][nx] == inf:
                    d[ny][nx] = d[y][x] + 1
                    nxt.append((nx, ny))
        frontier = nxt
    return d


# --------------------------------------------------------------------------
# Card: cream paper with a tan edge, a light top-left rim and a soft shade
# along the bottom and right. Built as a 24x24 card and cut into 9 pieces.
# --------------------------------------------------------------------------
def _card_full(n=24):
    mask = _rounded_mask(n, n)
    d = _layers(mask)
    g = blank(n, n)
    for y in range(n):
        for x in range(n):
            if d[y][x] < 0:
                continue
            br = min(n - 1 - y, n - 1 - x) < min(y, x)   # nearer bottom/right
            layer = d[y][x]
            if layer == 0:
                c = OUT
            elif layer == 1:
                c = PAPER_EDGE
            elif layer == 2:
                c = PAPER_SH if br else PAPER_L
            elif layer == 3 and br:
                c = PAPER_SH if (n - 1 - y) <= (n - 1 - x) or (x + y) % 2 == 0 else PAPER
            else:
                c = PAPER
            g[y][x] = c
    return g


def card():
    full = _card_full()
    out = []
    for py in (0, 8, 16):
        for px in (0, 8, 16):
            out.append(_crop(full, px, py, 8, 8))
    return out


def _outline_all(g):
    """Wraps every drawn pixel in a 1 px outline (8-connected)."""
    h, w = len(g), len(g[0])
    out = [row[:] for row in g]
    for y in range(h):
        for x in range(w):
            if g[y][x]:
                continue
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < w and 0 <= ny < h and g[ny][nx] and g[ny][nx] != OUT:
                        out[y][x] = OUT
    return out


def _stamp(g, text, x, y):
    rows = [r.strip() for r in text.strip("\n").split("\n")]
    for yy, r in enumerate(rows):
        for xx, ch in enumerate(r):
            if ch != "." and 0 <= y + yy < len(g) and 0 <= x + xx < len(g[0]):
                g[y + yy][x + xx] = _LEGEND[ch]


# Leaf fills (outlined afterwards): d = light leaf on the lit side, c = dark.
_LEAF_UP = """
..d.
.ddc
ddcc
.dc.
"""
_LEAF_RIGHT_DOWN = """
dd..
dcc.
.ccc
..cc
"""
_LEAF_LEFT = """
.dd.
ddcc
.ccc
"""
_LEAF_RIGHT = """
.dd.
dddc
.cc.
"""
_FLOWER = """
.11.
1e31
13e3
.33.
"""


def _vine_frame():
    g = blank(16, 16)
    # Stem along the top edge (row 3), round the corner, down the left (col 3).
    for x in range(5, 15):
        g[3 if x < 12 else 2][x] = LEAF_D
    for y in range(5, 15):
        g[y][3 if y < 12 else 2] = LEAF_D
    g[4][4] = LEAF_D
    _stamp(g, _LEAF_UP, 8, 0)
    _stamp(g, _LEAF_RIGHT_DOWN, 12, 4)
    _stamp(g, _LEAF_LEFT, 0, 8)
    _stamp(g, _LEAF_RIGHT, 4, 11)
    _stamp(g, _FLOWER, 2, 2)
    return _outline_all(g)


def card_vine():
    """Frame 0 sits on a card's top-left corner (the card's corner is at
    (4, 4) in the frame); frame 1 is the same vine turned round for the
    bottom-right corner, with its leaves re-lit from the top left."""
    v = _vine_frame()
    rot = [list(reversed(r)) for r in reversed(v)]
    rot = _remap(rot, {LEAF_D: LEAF_L, LEAF_L: LEAF_D, PAPER_L: PAPER_SH, PAPER_SH: PAPER_L})
    return [v, rot]


# --------------------------------------------------------------------------
# Buttons and pills: glossy strawberry red. Normal: face, gloss band, darker
# lip. Pressed: face moved down 2 px over the lip, gloss dimmer.
# --------------------------------------------------------------------------
def _button_full(h, pressed, w=24):
    lip = 0 if pressed else (4 if h >= 30 else 3)
    top = 2 if pressed else 0
    bh = h - top
    mask = _rounded_mask(w, bh)
    d = _layers(mask)
    g = blank(w, h)
    face_h = bh - lip           # rows of the face, including its top outline
    for y in range(bh):
        for x in range(w):
            if d[y][x] < 0:
                continue
            if d[y][x] == 0:
                c = OUT
            elif y >= face_h - 1:
                c = RED_D        # lip (the button's front side)
            else:
                c = RED
                dl, dr = x, w - 1 - x
                if y == 1 or dl == 1:
                    c = RED_L
                if not pressed:
                    if 2 <= y <= 3 and 3 <= dl and 3 <= dr:
                        c = GLOSS
                    elif y in (2, 3, 4) and d[y][x] >= 1:
                        c = RED_L
                    if y == face_h - 2 and d[y][x] >= 1:
                        c = RED_D if dr == 1 else c
                else:
                    if y == 2 and 3 <= dl and 3 <= dr:
                        c = RED_L
                if dr == 1 and y > 2 and c == RED:
                    c = RED_D
            g[top + y][x] = c
    # A small shine on the top-left of the face.
    if not pressed:
        g[top + 2][3] = GLOSS
        g[top + 3][2] = RED_L
    return g


def _caps(h):
    out = []
    for pressed in (False, True):
        full = _button_full(h, pressed)
        out += [_crop(full, 0, 0, 8, h), _crop(full, 8, 0, 8, h), _crop(full, 16, 0, 8, h)]
    return out


def button():
    return _caps(30)


def pill():
    return _caps(22)


# --------------------------------------------------------------------------
# Icons, 16x16, in the game's Icon order.
# --------------------------------------------------------------------------
# The pickup strawberry from objects.py, recoloured into this bank.
_BERRY = """
.......ff.......
......fdcf......
...ff.fcdf.ff...
..fdcffcdffcdf..
.ffd6cccccdccdf.
f5665fdcfdfdd67f
f51566fcf6f6667f
f56556666666677f
f66166616666677f
f66666666667777f
.f666166616777f.
.f66666666777f..
..f6666616777f..
...f66666777f...
....f677777f....
.....ffffff.....
"""

_FLAG = """
..ff............
.f9af...........
.f9aff..........
.f9a66fff.......
.f9a556666fff...
.f9a5666666666f.
.f9a666666666f..
.f9a66666667f...
.f9a6666677ff...
.f9a77777f......
.f9afff.........
.f9af...........
.f9af...........
.f9af...........
fbaaabf.........
fffffff.........
"""

_TROPHY = """
................
...ffffffffff...
.fff111eeeeafff.
f9fe1eeeeee9f9f.
f9fe1eeeeee9f9f.
.f9fe1eeeee9f9f.
..ffeeeeeea9ff..
....feeeeaaf....
.....feeaaf.....
......fe9f......
......fe9f......
.....feeaaf.....
....feeeeaaf....
....faaaaaaf....
....ffffffff....
................
"""

_PAUSE = """
................
................
..ffff...ffff...
..f12f...f12f...
..f12f...f12f...
..f12f...f12f...
..f12f...f12f...
..f12f...f12f...
..f12f...f12f...
..f12f...f12f...
..f13f...f13f...
..f23f...f23f...
..ffff...ffff...
................
................
................
"""



_SPEAKER_BASE = """
................
.......ff.......
......f1f.......
.....f11f.......
.ffff112f.......
.f111122f.......
.f122222f.......
.f122222f.......
.f222222f.......
.f233332f.......
.ffff332f.......
.....f32f.......
......f3f.......
.......ff.......
................
................
"""



_ARROW = """
................
................
.....ffffff.....
.....f1112f.....
.....f1112f.....
.....f1112f.....
.....f1122f.....
..ffff1122ffff..
..f1111112223f..
...f11112223f...
....f112223f....
.....f1223f.....
......f23f......
.......ff.......
................
................
"""


_HEART = """
................
..ffff...ffff...
.f8855f.f5666f..
f885566f566666f.
f8566666666667f.
f5666666666677f.
f5666666666677f.
.f66666666677f..
..f666666677f...
...f6666677f....
....f66677f.....
.....f677f......
......f7f.......
.......f........
................
................
"""


def _heart_empty():
    """The heart's outline with a dark red rim round a dark hollow."""
    g = _g(_HEART, 16, 16)
    out = blank(16, 16)
    for y in range(16):
        for x in range(16):
            if g[y][x] == OUT:
                out[y][x] = OUT
            elif g[y][x]:
                rim = any(g[y + dy][x + dx] == OUT for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                out[y][x] = RED_D if rim else WOOD_D
    return out


_WAVES = """
................
................
...........1....
............1...
.........1..1...
..........1..1..
..........1..1..
..........1..1..
..........1..1..
..........1..1..
.........1..1...
............1...
...........1....
................
................
................
"""

_CROSS = """
................
................
................
................
................
..........5...5.
...........5.5..
............6...
...........6.6..
..........6...7.
................
................
................
................
................
................
"""


def _speaker_with(overlay):
    g = _outline_all(_g(overlay, 16, 16))
    paste(g, _g(_SPEAKER_BASE, 16, 16))
    return g


def icons():
    return [
        _g(_HEART, 16, 16),
        _heart_empty(),
        _g(_BERRY, 16, 16),
        _g(_FLAG, 16, 16),
        _g(_TROPHY, 16, 16),
        _g(_PAUSE, 16, 16),
        _speaker_with(_WAVES),
        _speaker_with(_CROSS),
        _g(_ARROW, 16, 16),
    ]


# --------------------------------------------------------------------------
# Top bar: plain and dark so the score, hearts and distance read at a glance
# (the user found a detailed wooden plank too busy). Outline colour across
# rows 0-29 and a thin dark-wood line along the bottom.
# --------------------------------------------------------------------------
W_BAR, H_BAR = 320, 32


def hud_bar():
    return [[15 if y < H_BAR - 2 else 11 for _ in range(W_BAR)] for y in range(H_BAR)]


# --------------------------------------------------------------------------
# Calibration target: a ring of radius 10 and a cross 29 px long, 2 px
# strokes with a 1 px outline. Frame 0 pending (red), frame 1 done (leaf).
# --------------------------------------------------------------------------
def cal_target():
    frames = []
    for light, mid, dark in ((RED, RED, RED_D), (LEAF_L, LEAF_L, LEAF_D)):
        g = blank(32, 32)
        c = 15.5
        stroke = set()
        for y in range(32):
            for x in range(32):
                r = math.hypot(x - c, y - c)
                if 9.0 <= r <= 11.0:
                    stroke.add((x, y))
                if (abs(x - c) <= 1 and abs(y - c) <= 14.5) or (abs(y - c) <= 1 and abs(x - c) <= 14.5):
                    stroke.add((x, y))
        for (x, y) in stroke:
            # Lit along the top/left edge of each stroke, shaded along the bottom/right.
            if (x + 1, y) not in stroke or (x, y + 1) not in stroke:
                g[y][x] = dark
            elif (x - 1, y) not in stroke or (x, y - 1) not in stroke:
                g[y][x] = light
            else:
                g[y][x] = mid
        for y in range(32):
            for x in range(32):
                if g[y][x]:
                    continue
                if any((x + dx, y + dy) in stroke for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
                    g[y][x] = OUT
        frames.append(g)
    return frames
