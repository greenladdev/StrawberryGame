"""Backgrounds and ground at screen resolution (bank-indexed, 16 colours each).

The sky is not an image: GameScene draws it procedurally (bank 6 gradient).

Layer sizes match docs/superpowers/specs/2026-12-11-detailed-art-design.md.
Every layer repeats horizontally without a seam.
"""
import math
import random

from .common import blank, dith

W = 320


def _puff(g, cx, cy, r):
    h = len(g)
    for y in range(-r, r + 1):
        for x in range(-r, r + 1):
            q = (x * x + y * y) / (r * r)
            if x * x + y * y > r * r - r or not 0 <= cy + y < h:   # no 1-px nubs
                continue
            shade = (y + r * 0.6) / (r * 1.8) + q * 0.3
            k = max(0, min(3, int(shade * 3.2)))
            g[cy + y][(cx + x) % W] = 1 + k


def clouds():
    """320 x 64, transparent background, three shaded clouds."""
    g = blank(W, 64)
    for cx, cy in ((48, 30), (168, 22), (262, 38)):
        for dx, dy, r in ((-14, 4, 10), (0, 0, 14), (14, 4, 10), (26, 6, 8)):
            _puff(g, cx + dx, cy + dy, r)
    return g


def _hills(h, base, amp, c1, c2, phase):
    g = blank(W, h)
    for x in range(W):
        a = 2 * math.pi * x / W
        top = base - amp * (0.6 * math.sin(c1 * a + phase) + 0.4 * math.sin(c2 * a + phase * 0.3))
        slope = math.cos(c1 * a + phase)
        for y in range(max(0, int(top)), h):
            depth = (y - top) / 28
            k = 0 if depth < 0.08 else 1 if depth < 0.5 else 2 if depth < 1.2 else 3
            if k == 2 and dith(x, y, (depth - 0.5) / 0.7 * 0.6):
                k = 3
            if k == 1 and slope > 0.5 and dith(x, y, 0.5):
                k = 2
            g[y][x] = 1 + k
    return g


def far_hills():
    return _hills(80, base=40, amp=18, c1=2, c2=5, phase=1.3)


def near_hills():
    return _hills(64, base=30, amp=14, c1=3, c2=7, phase=0.4)


def hedge():
    """320 x 48: a row of rounded bushes lit from the top left, solid at the base."""
    g = blank(W, 48)
    n = 13
    # Each bush overlaps the one on its left. Drawing the copies one width to
    # either side in left-to-right order keeps that true across the wrap.
    for k in (-1, 0, 1):
        for i in range(n):
            cx = round(i * W / n) + k * W
            r = 16 + ((i * 7) % 4) * 2
            cy = 30 + (i % 3) * 4
            for y in range(-r, r + 1):
                for x in range(-r, r + 1):
                    if x * x + y * y > r * r - r:   # no 1-px nubs
                        continue
                    if not (0 <= cy + y < 48 and 0 <= cx + x < W):
                        continue
                    lit = 1 - ((x + r * 0.5) ** 2 + (y + r * 0.6) ** 2) / (r * r * 2.2)
                    kk = int(lit * 4 + (0.4 if dith(cx + x, cy + y, 0.5) else 0))
                    if (x * 3 + y * 5 + i) % 11 == 0:
                        kk += 1   # leaf flecks
                    g[cy + y][cx + x] = 1 + max(0, min(4, kk))
    for y in range(40, 48):
        for x in range(W):
            if g[y][x] == 0:
                g[y][x] = 1
    return g


# ---- ground tiles: 10 frames of 32x32 (frame N = tile id N) ----------------
GRASS = (1, 2, 3, 4)          # dark .. light
SOIL = (5, 6, 7, 8, 9)        # light .. dark
PEBBLE = (10, 11, 12)         # light .. dark
WOOD = (13, 14, 15)           # light .. dark


def _soil(g, y0, seed):
    rnd = random.Random(seed)
    for y in range(y0, 32):
        for x in range(32):
            n = (x * 7 + y * 13 + (x * y) % 5) % 9
            g[y][x] = SOIL[1] if n < 4 else SOIL[2] if n < 7 else SOIL[3]
            if dith(x, y, 0.15):
                g[y][x] = SOIL[0]
    # Pebbles of different sizes, spread out and away from the tile edges so
    # tiles join cleanly and the repeat is not a grid of identical dashes.
    spots = [(8, 0.15, 3, 2), (23, 0.55, 2, 1), (13, 0.95, 2, 2), (26, 0.05, 1, 1)]
    off = rnd.randint(0, 3)
    for j, (px, fy, rx, ry) in enumerate(spots):
        px = (px + off * 5) % 22 + 5
        py = y0 + 3 + int(fy * (28 - ry - y0 - 3))
        for yy in range(-ry, ry + 2):
            for xx in range(-rx - 1, rx + 2):
                inside = (xx * xx) / ((rx + 0.5) ** 2) + (yy * yy) / ((ry + 0.5) ** 2) <= 1
                if inside:
                    g[py + yy][px + xx] = PEBBLE[0] if yy < 0 and xx <= 0 else PEBBLE[1] if yy < ry else PEBBLE[2]
                elif yy == ry + 1 and abs(xx) <= rx:
                    g[py + yy][px + xx] = SOIL[4]   # shadow under the pebble


def _grass_top(g):
    """Grass from the tile's top row (the physics surface) down to row 13."""
    for x in range(32):
        notch = (x * 5 + 3) % 7 < 2          # small gaps along the top edge
        for y in range(0, 14):
            if y == 0 and notch:
                continue
            k = 3 if y < 2 else 2 if y < 5 else 1 if y < 10 else 0
            if k == 2 and (x * 3 + y) % 7 == 0:
                k = 3                          # blade highlights
            if k == 1 and dith(x, y, 0.35):
                k = 0
            g[y][x] = GRASS[k]


def _cut_corner(g, left, rows):
    """Rounds the top corner of an edge tile and darkens the edge column."""
    for y in range(rows):
        for x in range(4 - min(4, y)):
            g[y][x if left else 31 - x] = 0
    for y in range(4, 32):
        g[y][0 if left else 31] = SOIL[4] if y >= 14 else GRASS[0]


def _platform(g, left_end=False, right_end=False):
    for y in range(0, 12):
        for x in range(32):
            k = 0 if y < 2 else 1 if y < 9 else 2
            if 2 <= y < 9 and x % 16 == 15:
                k = 2                      # plank joint
            elif y in (4, 7) and (x * 5 + y * 3) % 13 < 4:
                k = 2                      # wood grain
            elif y == 2 and x % 16 == 0:
                k = 0                      # lit edge after a joint
            g[y][x] = WOOD[k]
    if left_end or right_end:
        for y in range(12):
            for x in range(3):
                if y < 3 - x or y > 8 + x:
                    g[y][x if left_end else 31 - x] = 0


def tiles():
    frames = [blank(32, 32) for _ in range(10)]
    # 1 grass top, 4/5 grass top left/right edge
    for i in (1, 4, 5):
        _soil(frames[i], 14, seed=i)
        _grass_top(frames[i])
    _cut_corner(frames[4], True, 6)
    _cut_corner(frames[5], False, 6)
    # 2 soil, 8/9 soil left/right edge
    for i in (2, 8, 9):
        _soil(frames[i], 0, seed=i)
    for y in range(32):
        frames[8][y][0] = SOIL[4]
        frames[9][y][31] = SOIL[4]
    # 3 platform, 6/7 platform ends
    _platform(frames[3])
    _platform(frames[6], left_end=True)
    _platform(frames[7], right_end=True)
    return frames
