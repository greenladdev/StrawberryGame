#!/usr/bin/env python3
"""Generates the art as indexed PNGs in assets_src/.

    python3 tools/make_placeholder_art.py                 # every image
    python3 tools/make_placeholder_art.py --only mia seed  # just these

The bank-0 UI images (heart, pause icon, logo strawberry) are drawn from the
ASCII grids in this file at their old 1x size ("scale": 2 in assets.json).
Everything else is drawn at screen resolution by the generators in
tools/art/, each in its own palette bank.

The PNGs it writes are the real source assets. Once you repaint a file in a
pixel editor (Aseprite, Piskel, LibreSprite), leave its name out of --only so
this script doesn't overwrite it.

ASCII legend for the bank-0 grids (palette index):
  .  0 transparent            b  1 horizon / water      h  2 hills
  H  3 hills shade            D  4 dark green           g  5 leaf green
  s  6 soil                   S  7 soil dark            r  8 strawberry red
  R  9 dark red               y 10 gold                  w 11 white
  m 12 brown                  k 13 skin                 p 14 pink
  o 15 outline
"""
import argparse
import json
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art import backgrounds, common, font, mia, objects  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets_src")
LEGEND = {c: i for i, c in enumerate(".bhHDgsSrRywmkpo")}


def grid(text, w, h):
    rows = [r for r in text.strip("\n").split("\n")]
    rows = [r.strip() for r in rows]
    if len(rows) != h:
        raise ValueError(f"expected {h} rows, got {len(rows)}:\n{text}")
    out = []
    for y, r in enumerate(rows):
        if len(r) != w:
            raise ValueError(f"row {y} is {len(r)} wide, expected {w}: '{r}'")
        out.append([LEGEND[c] for c in r])
    return out


def palette_bytes():
    with open(os.path.join(SRC, "palettes.json")) as f:
        pal = json.load(f)
    bank0 = next(b for b in pal["banks"] if b["bank"] == 0)
    colours = bank0["all"] if "all" in bank0 else bank0["settings"]["garden"]
    out = []
    for c in colours:
        out += [int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16)]
    return out + [0] * (768 - len(out))


def save(name, frames, subdir):
    """frames: list of 2D index grids, all the same size; saved side by side."""
    h, w = len(frames[0]), len(frames[0][0])
    img = Image.new("P", (w * len(frames), h), 0)
    img.putpalette(palette_bytes())
    px = img.load()
    for i, g in enumerate(frames):
        assert len(g) == h and all(len(r) == w for r in g), name
        for y in range(h):
            for x in range(w):
                px[i * w + x, y] = g[y][x]
    path = os.path.join(SRC, subdir, name + ".png")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path, transparency=0)
    return path, w, h, len(frames)


# ----------------------------------------------------------------------------
# Icons (Mia is in art/mia.py, pickups and hazards in art/objects.py)
# ----------------------------------------------------------------------------
HEART = grid("""
........
.oo..oo.
orrooRro
orrrrrRo
.orrrRo.
..orRo..
...oo...
........
""", 8, 8)

PAUSE = grid("""
........
.ww..ww.
.ww..ww.
.ww..ww.
.ww..ww.
.ww..ww.
.ww..ww.
........
""", 8, 8)

BIG_STRAWBERRY = grid("""
......gD.Dg.....
....gDgDgDgDg...
.....DgDgDgD....
...oorrrrrrroo..
..orrrryrrrrrro.
.orryrrrrryrrrro
.orrrrrrrrrrrrRo
.orrrryrrrrryrRo
..orrrrrrrrrrRo.
..orryrrryrrRRo.
...orrrrrrrrRo..
...orrryrrrRRo..
....orrrrrRRo...
.....orrrRRo....
......oRRRo.....
.......ooo......
""", 16, 16)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="*", help="regenerate only these asset names")
    args = ap.parse_args()

    jobs = {
        "heart":       (lambda: [HEART], "sprites"),
        "pause":       (lambda: [PAUSE], "sprites"),
        "logo_berry":  (lambda: [BIG_STRAWBERRY], "sprites"),
    }
    for name, (make, sub) in jobs.items():
        if args.only and name not in args.only:
            continue
        path, w, h, n = save(name, make(), sub)
        print(f"{os.path.relpath(path, ROOT)}: {n} x {w}x{h}")

    banked = {
        # name: (make, subdir, bank). The sky has no image: GameScene draws it.
        "clouds":     (lambda: [backgrounds.clouds()], "tiles", 7),
        "far_hills":  (lambda: [backgrounds.far_hills()], "tiles", 8),
        "near_hills": (lambda: [backgrounds.near_hills()], "tiles", 9),
        "hedge":      (lambda: [backgrounds.hedge()], "tiles", 10),
        "tiles":      (lambda: backgrounds.tiles(), "tiles", 11),
        "mia":        (lambda: mia.mia_frames(), "sprites", 1),
        "strawberry": (lambda: [objects.strawberry()], "sprites", 2),
        "golden":     (lambda: [objects.golden()], "sprites", 2),
        "seed":       (lambda: [objects.seed()], "sprites", 2),
        "sparkle":    (lambda: objects.sparkle(), "sprites", 2),
        "slug":       (lambda: objects.slug(), "sprites", 3),
        "puddle":     (lambda: [objects.puddle()], "sprites", 3),
        "bramble":    (lambda: [objects.bramble()], "sprites", 3),
        "beetle":     (lambda: objects.beetle(), "sprites", 3),
        "bird":       (lambda: objects.bird(), "sprites", 4),
        "bee":        (lambda: objects.bee(), "sprites", 4),
        "dragonfly":  (lambda: objects.dragonfly(), "sprites", 4),
        "vine":       (lambda: objects.vine(), "sprites", 5),
        "font_regular": (lambda: font.regular(), "ui", 13),
        "font_heading": (lambda: font.heading(), "ui", 13),
    }
    for name, (make, sub, bank) in banked.items():
        if args.only and name not in args.only:
            continue
        path, w, h, n = common.save(name, make(), sub, bank)
        print(f"{os.path.relpath(path, ROOT)}: {n} x {w}x{h} (bank {bank})")


if __name__ == "__main__":
    sys.exit(main())
