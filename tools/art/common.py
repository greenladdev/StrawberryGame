"""Shared helpers for the art generators: palettes, grids, dithering, saving."""
import json
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "assets_src")

BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def dith(x, y, t):
    """Ordered dither: True on roughly fraction t (0..1) of pixels."""
    return t * 16 > BAYER[y & 3][x & 3] + 0.5


def blank(w, h):
    return [[0] * w for _ in range(h)]


def grid(text, legend, w, h):
    """Parses an ASCII drawing. `legend` maps characters to colour indices."""
    rows = [r.strip() for r in text.strip("\n").split("\n")]
    if len(rows) != h:
        raise ValueError(f"expected {h} rows, got {len(rows)}")
    out = []
    for y, r in enumerate(rows):
        if len(r) != w:
            raise ValueError(f"row {y}: expected {w} columns, got {len(r)}: {r!r}")
        out.append([legend[ch] for ch in r])
    return out


def paste(dst, src, ox=0, oy=0):
    """Copies non-zero pixels of src onto dst at (ox, oy), clipped."""
    for y, row in enumerate(src):
        for x, v in enumerate(row):
            if v and 0 <= oy + y < len(dst) and 0 <= ox + x < len(dst[0]):
                dst[oy + y][ox + x] = v


def flip(g):
    return [list(reversed(r)) for r in g]


def bank_colours(bank, setting="garden"):
    """The 16 hex colours of a bank for a setting, from palettes.json."""
    with open(os.path.join(SRC, "palettes.json")) as f:
        pal = json.load(f)
    b = next(b for b in pal["banks"] if b["bank"] == bank)
    return b["all"] if "all" in b else b["settings"][setting]


def save(name, frames, subdir, bank):
    """Saves frames (2D index grids, all the same size) side by side as an
    indexed PNG whose embedded palette is the bank's garden colours."""
    h, w = len(frames[0]), len(frames[0][0])
    img = Image.new("P", (w * len(frames), h), 0)
    pal = []
    for c in bank_colours(bank):
        pal += [int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16)]
    img.putpalette(pal + [0] * (768 - len(pal)))
    px = img.load()
    for i, g in enumerate(frames):
        assert len(g) == h and all(len(r) == w for r in g), name
        for y in range(h):
            for x in range(w):
                assert 0 <= g[y][x] <= 15, f"{name}: colour {g[y][x]} at ({x},{y})"
                px[i * w + x, y] = g[y][x]
    path = os.path.join(SRC, subdir, name + ".png")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path, transparency=0)
    return path, w, h, len(frames)
