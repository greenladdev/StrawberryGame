"""The title logo (palette bank 14): "MIA'S" in chunky strawberry letters
over "STRAWBERRY ADVENTURE" in cream, plus the bobbing berry and the sparkle
that glints across the letters.

Bank 14 colours: 1-4 berry red light -> deep, 5-7 leaf dark/mid/light,
8-10 cream letter fill light -> dark, 11-12 gold light/dark, 13 white,
14 pink, 15 outline. Light comes from the top left.

The big letters are drawn as fat round-ended strokes (every pixel within a
stroke's radius of its centre line), so they come out soft and bubbly at any
size. Each letter is then shaded like a strawberry: a pink rim and a glossy
shine on its top left, a darker red lower right, a few gold seeds, a deep red
3D side below, and a thick dark outline around the whole word so it reads on
any sky. The small words reuse the game font's letter shapes, stretched to
9 px tall, in cream.
"""
import math

from .common import blank, dith
from .font import _REGULAR, _mask

OUT = 15
BERRY_L, BERRY, BERRY_D, BERRY_DEEP = 1, 2, 3, 4
LEAF_D, LEAF, LEAF_L = 5, 6, 7
CREAM_L, CREAM, CREAM_D = 8, 9, 10
GOLD, GOLD_D = 11, 12
WHITE, PINK = 13, 14

W, H = 216, 64
# Empty 16x16 spots for the bobbing berries (the game draws them there).
BERRY_SPOTS = ((15, 11), (185, 11))

N4 = ((1, 0), (-1, 0), (0, 1), (0, -1))
N8 = N4 + ((1, 1), (-1, 1), (1, -1), (-1, -1))


# --------------------------------------------------------------------------
# Masks
# --------------------------------------------------------------------------
def _seg_dist(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    L = dx * dx + dy * dy
    t = 0 if L == 0 else max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / L))
    return math.hypot(px - (ax + t * dx), py - (ay + t * dy))


def _arc(cx, cy, rx, ry, a0, a1, n=24):
    """Points along an elliptical arc, angles in degrees (0 = right, 90 = down)."""
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cy + ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def _strokes(paths, r, w, h):
    """Mask of every pixel whose centre is within r of one of the polylines."""
    m = [[False] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            px, py = x + 0.5, y + 0.5
            for p in paths:
                if any(_seg_dist(px, py, *p[i], *p[i + 1]) <= r for i in range(len(p) - 1)):
                    m[y][x] = True
                    break
    return m


def _erase(m, paths, r):
    """Clears pixels within r of the polylines (cuts counters)."""
    for y in range(len(m)):
        for x in range(len(m[0])):
            px, py = x + 0.5, y + 0.5
            for p in paths:
                if any(_seg_dist(px, py, *p[i], *p[i + 1]) <= r for i in range(len(p) - 1)):
                    m[y][x] = False
                    break
    return m


# Big letters: 32 px tall, strokes of radius 4 (8-9 px stems). Each letter
# is tilted a few degrees so the word bounces.
_R = 3.9
_LH = 32


def _tilt(paths, deg, cx, cy):
    a = math.radians(deg)
    ca, sa = math.cos(a), math.sin(a)
    return [[(cx + (x - cx) * ca - (y - cy) * sa, cy + (x - cx) * sa + (y - cy) * ca) for x, y in p]
            for p in paths]


def _letter(paths, w, tilt):
    return _strokes(_tilt(paths, tilt, w / 2, _LH / 2), _R, w, _LH), w


def _letter_M(tilt=0):
    w, s = 38, _R + 0.7
    return _letter([[(s, _LH - s), (s + 0.5, s + 0.5), (w / 2, _LH * 0.58), (w - s - 0.5, s + 0.5),
                     (w - s, _LH - s)]], w, tilt)


def _letter_I(tilt=0):
    w = 12
    return _letter([[(w / 2, _R + 0.7), (w / 2, _LH - _R - 0.7)]], w, tilt)


def _letter_A(tilt=0):
    w, s = 34, _R + 0.7
    top = _arc(w / 2, 15, w / 2 - s, 15 - s, 180, 360)
    legs = [[(s, _LH - s), (s, 15)], [(w - s, 15), (w - s, _LH - s)]]
    bar = [(s, 22.5), (w - s, 22.5)]
    return _letter([top, bar] + legs, w, tilt)


def _letter_S(tilt=0):
    w, s = 30, _R + 0.7
    cx = w / 2
    ry = (_LH / 2 - s) / 2 + 0.3
    upper = _arc(cx, s + ry, cx - s, ry, -40, -270, 30)    # top right, over the top, down the left
    lower = _arc(cx, _LH - s - ry, cx - s, ry, -90, 140, 30)   # round the right and bottom to the lower left
    return _letter([upper, lower], w, tilt)


def _place(canvas, mask, ox, oy, val):
    for y, row in enumerate(mask):
        for x, v in enumerate(row):
            if v and 0 <= oy + y < len(canvas) and 0 <= ox + x < len(canvas[0]):
                canvas[oy + y][ox + x] = val


def _dilate(m, n=N8):
    h, w = len(m), len(m[0])
    out = [row[:] for row in m]
    for y in range(h):
        for x in range(w):
            if m[y][x]:
                continue
            for dx, dy in n:
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h and m[ny][nx]:
                    out[y][x] = True
                    break
    return out


def _inside(m, x, y):
    return 0 <= y < len(m) and 0 <= x < len(m[0]) and m[y][x]


# --------------------------------------------------------------------------
# Leaves and the little strawberry apostrophe (shaded fills, outlined later
# with everything else).
# --------------------------------------------------------------------------
def _leaf(cx, cy, length, width, angle):
    """Mask points and shades of a pointed leaf: light on its upper side,
    dark on the lower, a light midrib."""
    a = math.radians(angle)
    ux, uy = math.cos(a), math.sin(a)
    vx, vy = -uy, ux
    out = {}
    R = int(length) + 2
    for y in range(int(cy) - R, int(cy) + R + 1):
        for x in range(int(cx) - R, int(cx) + R + 1):
            px, py = x + 0.5 - cx, y + 0.5 - cy
            t = px * ux + py * uy           # along the leaf, 0 at the stem end
            s = px * vx + py * vy           # across
            if t < 0 or t > length:
                continue
            half = width / 2 * math.sin(math.pi * t / length) ** 0.8
            if abs(s) > half:
                continue
            if abs(s) < 0.6 and 1 < t < length - 2:
                c = LEAF_L
            elif (s < 0) == (vy > 0):       # the side facing up
                c = LEAF_L if abs(s) > half - 1.2 else LEAF
            else:
                c = LEAF_D if abs(s) > half - 1.6 else LEAF
            out[(x, y)] = c
    return out


def _berry_shape(w, h):
    """A strawberry: round shoulders narrowing to a soft point."""
    m = [[False] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            u = (x + 0.5) / w * 2 - 1           # -1..1
            v = (y + 0.5) / h                   # 0 top .. 1 bottom
            half = 1.0 - 0.9 * v ** 1.6 if v > 0.25 else 0.88 + 0.12 * math.sin(v / 0.25 * math.pi / 2)
            if v < 0.08:
                half = 0.6
            if abs(u) <= half:
                m[y][x] = True
    return m


def _shade_berry(mask, seeds=True, seed_step=5, shine=True):
    """Strawberry shading for any mask: pink rim and shine top left, deep
    red bottom right, gold seeds in a staggered grid."""
    h, w = len(mask), len(mask[0])
    g = blank(w, h)
    ys = [y for y in range(h) if any(mask[y])]
    top, bot = ys[0], ys[-1]
    for y in range(h):
        for x in range(w):
            if not mask[y][x]:
                continue
            ul = not _inside(mask, x - 1, y) or not _inside(mask, x, y - 1)
            ul2 = not _inside(mask, x - 2, y - 1) or not _inside(mask, x - 1, y - 2)
            dr = not _inside(mask, x + 1, y) or not _inside(mask, x, y + 1)
            dr2 = not _inside(mask, x + 2, y + 1) or not _inside(mask, x + 1, y + 2)
            f = (y - top) / max(1, bot - top)
            c = BERRY
            if f > 0.6 and dith(x, y, min(1.0, (f - 0.6) * 5.0)):
                c = BERRY_D
            if dr2:
                c = BERRY_D
            if dr:
                c = BERRY_DEEP if f > 0.5 or not _inside(mask, x + 1, y) else BERRY_D
            if ul2 and not dr:
                c = BERRY_L if f < 0.7 else c
            if ul and not dr:
                c = PINK if f < 0.75 else BERRY_L
            if shine and ul2 and not ul and not dr and f < 0.34 and x < w * 0.6:
                c = WHITE
            g[y][x] = c
    if seeds:
        for y in range(top + 3, bot - 1, seed_step - 1):
            row = (y - top) // (seed_step - 1)
            for x in range(1 + (row % 2) * (seed_step // 2), w - 1, seed_step):
                if all(_inside(mask, x + dx, y + dy) for dx in (-2, -1, 0, 1, 2) for dy in (-2, -1, 0, 1, 2)) \
                        and g[y][x] in (BERRY, BERRY_D):
                    g[y][x] = GOLD
                    if g[y + 1][x] in (BERRY, BERRY_D):
                        g[y + 1][x] = BERRY_DEEP if g[y + 1][x] == BERRY_D else BERRY_D
    return g


def _blossom(cx, cy):
    """A five-petal strawberry flower: white petals shaded cream on the
    lower right, a gold centre."""
    out = {}
    for i in range(5):
        a = math.radians(-90 + i * 72)
        px, py = cx + 2.9 * math.cos(a), cy + 2.9 * math.sin(a)
        for y in range(int(cy) - 6, int(cy) + 7):
            for x in range(int(cx) - 6, int(cx) + 7):
                d = math.hypot(x + 0.5 - px, y + 0.5 - py)
                if d <= 2.3:
                    lower_right = (x + 0.5 - px) + (y + 0.5 - py) > 1.6
                    if (x, y) not in out or out[(x, y)] == CREAM_D:
                        out[(x, y)] = CREAM_D if lower_right else WHITE
    for y in range(int(cy) - 2, int(cy) + 3):
        for x in range(int(cx) - 2, int(cx) + 3):
            d = math.hypot(x + 0.5 - cx, y + 0.5 - cy)
            if d <= 1.6:
                out[(x, y)] = GOLD if (x + 0.5 - cx) + (y + 0.5 - cy) < 0.5 else GOLD_D
    return out


def _calyx(cx, cy, size=1.0):
    """A strawberry's leafy cap: five pointed leaves fanning from (cx, cy)."""
    pts = {}
    for ang, ln in ((180, 6), (205, 7), (270, 5), (335, 7), (0, 6)):
        pts.update(_leaf(cx, cy, ln * size, 3.6 * size, ang))
    return pts


# --------------------------------------------------------------------------
# The logo
# --------------------------------------------------------------------------
def _subtitle_mask(ch):
    """A game-font capital stretched from 7 to 9 rows (rows 2 and 4 doubled)."""
    m = _mask(_REGULAR[ch])
    return [m[i] for i in (0, 1, 2, 2, 3, 4, 4, 5, 6)]


def _subtitle(text, gap=2, space=5):
    """Cream words: fill rows light -> dark, returned as (grid, width)."""
    cells = []
    for ch in text:
        if ch == " ":
            cells.append(None)
            continue
        cells.append(_subtitle_mask(ch))
    width = sum(space if c is None else len(c[0]) + gap for c in cells) - gap
    g = blank(width, 9)
    x = 0
    for c in cells:
        if c is None:
            x += space
            continue
        for y, row in enumerate(c):
            for xx, v in enumerate(row):
                if v:
                    g[y][x + xx] = CREAM_L if y < 3 else CREAM if y < 6 else CREAM_D
        x += len(c[0]) + gap
    # A white shine on the top-left pixel of each stroke start.
    for y in range(9):
        for xx in range(width):
            if g[y][xx] and (xx == 0 or not g[y][xx - 1]) and (y == 0 or not g[y - 1][xx]):
                g[y][xx] = WHITE
    return g, width


def logo():
    g = blank(W, H)

    # --- "MIA'S" -----------------------------------------------------------
    letters = [_letter_M(-3), _letter_I(4), _letter_A(-2), None, _letter_S(5)]
    gap = 4
    apos_w = 12
    total = sum((apos_w if l is None else l[1]) for l in letters) + gap * (len(letters) - 1)
    x = (W - total) // 2
    bounce = [1, 4, 0, 0, 3]          # a playful, uneven baseline
    fill = [[0] * W for _ in range(H)]      # shaded letter pixels
    word = [[False] * W for _ in range(H)]
    apos_x = 0
    for l, dy in zip(letters, bounce):
        if l is None:
            apos_x = x
            x += apos_w + gap
            continue
        m, lw = l
        sh = _shade_berry(m)
        for yy in range(_LH):
            for xx in range(lw):
                if m[yy][xx]:
                    fill[2 + dy + yy][x + xx] = sh[yy][xx]
                    word[2 + dy + yy][x + xx] = True
        x += lw + gap

    # The apostrophe is a little strawberry, hung tilted with its cap on.
    bm = _berry_shape(9, 11)
    bsh = _shade_berry(bm, seed_step=4)
    ax, ay = apos_x + 2, 6
    for yy in range(11):
        for xx in range(9):
            if bm[yy][xx]:
                fill[ay + yy][ax + xx] = bsh[yy][xx]
                word[ay + yy][ax + xx] = True
    extra = dict(_calyx(ax + 4.5, ay + 1.0, 0.75))

    # Leaves tucked on the word: a sprig on the M's left shoulder and on the
    # S's top right, and a stem with two leaves sprouting from the I.
    extra.update(_leaf(46, 9, 9, 5, 200))
    extra.update(_leaf(46, 9, 8, 4.5, 250))
    sx = (W + total) // 2
    extra.update(_leaf(sx - 6, 9, 9, 5, 340))
    extra.update(_leaf(sx - 6, 9, 8, 4.5, 290))
    for (px, py), c in extra.items():
        if 0 <= px < W and 0 <= py < H:
            fill[py][px] = c
            word[py][px] = True

    # 3D side: the word pushed down 3 px and right 1 px, in deep red.
    side = [[False] * W for _ in range(H)]
    for y in range(H):
        for x in range(W):
            if not word[y][x]:
                for d in (1, 2, 3):
                    if _inside(word, x - (1 if d > 1 else 0), y - d) and fill[y - d][x - (1 if d > 1 else 0)] not in (LEAF_D, LEAF, LEAF_L):
                        side[y][x] = True
                        break
    solid = [[word[y][x] or side[y][x] for x in range(W)] for y in range(H)]
    outline = _dilate(_dilate(solid, N8), N4)

    # --- "STRAWBERRY ADVENTURE" ---------------------------------------------
    sub, sw = _subtitle("STRAWBERRY ADVENTURE")
    sub_x = (W - sw) // 2
    sub_top = 46
    sub_fill = [[0] * W for _ in range(H)]
    for xx in range(sw):
        # A gentle smile: the ends sit 3 px higher than the middle.
        u = (xx - sw / 2) / (sw / 2)
        dy = round(3 * (1 - u * u)) - 3
        for yy in range(9):
            v = sub[yy][xx]
            if v:
                sub_fill[sub_top + yy + dy][sub_x + xx] = v
    # Strawberry blossoms with a leaf at both ends of the words.
    for bx, flip in ((sub_x - 11, False), (sub_x + sw + 10, True)):
        by = sub_top + 1
        for (px, py), c in _leaf(bx, by + 2, 8, 4.5, 60 if flip else 120).items():
            sub_fill[py][px] = c
        for (px, py), c in _blossom(bx, by).items():
            sub_fill[py][px] = c
    sub_solid = [[bool(sub_fill[y][x]) for x in range(W)] for y in range(H)]
    # Outline: 1 px all round, plus a 2 px drop shadow below.
    sub_out = _dilate(sub_solid, N8)
    sub_out = [[sub_out[y][x] or (y > 1 and (sub_solid[y - 1][x] or sub_solid[y - 2][x])) for x in range(W)]
               for y in range(H)]
    sub_out = _dilate(sub_out, N4)

    for y in range(H):
        for x in range(W):
            if outline[y][x] or sub_out[y][x]:
                g[y][x] = OUT
            if side[y][x]:
                g[y][x] = BERRY_DEEP
            if fill[y][x]:
                g[y][x] = fill[y][x]
            if sub_fill[y][x]:
                g[y][x] = sub_fill[y][x]

    for bx, by in BERRY_SPOTS:
        for y in range(by, by + 16):
            for x in range(bx, bx + 16):
                assert g[y][x] == 0, f"logo pixel in the berry spot at ({x},{y})"
    return g


# --------------------------------------------------------------------------
# The bobbing berry and the sparkle
# --------------------------------------------------------------------------
def logo_berry():
    g = blank(16, 16)
    m = _berry_shape(12, 12)
    sh = _shade_berry(m, seed_step=4)
    solid = [[False] * 16 for _ in range(16)]
    for y in range(12):
        for x in range(12):
            if m[y][x]:
                g[3 + y][2 + x] = sh[y][x]
                solid[3 + y][2 + x] = True
    for (x, y), c in _calyx(7.5, 3.5, 0.8).items():
        if 0 <= x < 16 and 0 <= y < 16:
            g[y][x] = c
            solid[y][x] = True
    # A little stem.
    for y in (1, 2):
        g[y][8] = LEAF
        solid[y][8] = True
    # Shine.
    g[6][4] = WHITE
    g[7][4] = WHITE
    g[6][5] = WHITE
    out = _dilate(solid, N4)
    for y in range(16):
        for x in range(16):
            if out[y][x] and not solid[y][x]:
                g[y][x] = OUT
    return g


def logo_sparkle():
    """A four-point twinkle: small, large, medium, tiny."""
    frames = []
    for arm, core, diag in ((3, 0, 0), (7, 1, 2), (5, 1, 1), (2, 0, 0)):
        g = blank(16, 16)
        c = 7
        for d in range(-arm, arm + 1):
            a = abs(d)
            col = WHITE if a <= max(1, arm // 2) else GOLD
            if a == arm and arm > 2:
                col = GOLD_D if arm >= 5 else GOLD
            g[c][c + d] = col
            g[c + d][c] = col
        if core:
            for dx, dy in N8:
                if abs(dx) + abs(dy) == 2:
                    g[c + dy][c + dx] = GOLD
            for dx, dy in N4:
                g[c + dy][c + dx] = WHITE
        for d in range(1, diag + 1):
            for sx, sy in ((1, 1), (-1, 1), (1, -1), (-1, -1)):
                g[c + sy * (d + 1)][c + sx * (d + 1)] = GOLD if d == 1 else GOLD_D
        frames.append(g)
    return frames
