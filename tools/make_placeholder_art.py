#!/usr/bin/env python3
"""Generates the placeholder pixel art as indexed PNGs in assets_src/.

Run once (or after editing the ASCII art below):
    python3 tools/make_placeholder_art.py

The PNGs it writes are the real source assets. Once you start repainting them
in a pixel editor (Aseprite, Piskel, LibreSprite), stop running this script,
or run it with --only <name> to regenerate specific files.

ASCII legend (palette index):
  .  0 sky / transparent      b  1 horizon / water      h  2 hills
  H  3 hills shade            D  4 dark green           g  5 leaf green
  s  6 soil                   S  7 soil dark            r  8 strawberry red
  R  9 dark red               y 10 gold                  w 11 white
  m 12 Mia hair (brown)       k 13 Mia skin             p 14 Mia dress
  o 15 outline
"""
import argparse
import json
import math
import os
import random
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art import backgrounds, common, objects  # noqa: E402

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


def blank(w, h):
    return [[0] * w for _ in range(h)]


def paste(dst, src, ox=0, oy=0, transparent=True):
    for y, row in enumerate(src):
        for x, v in enumerate(row):
            if transparent and v == 0:
                continue
            yy, xx = oy + y, ox + x
            if 0 <= yy < len(dst) and 0 <= xx < len(dst[0]):
                dst[yy][xx] = v
    return dst


def flip(g):
    return [list(reversed(r)) for r in g]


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
# Mia: 16x24, facing right. Brown hair in a pigtail (at the back = left), no hat.
# ----------------------------------------------------------------------------
MIA_HEAD = grid("""
......oooo......
.....ommmmo.....
....ommmmmmo....
....ommmmmkko...
....ommmkkkkko..
....ommkkkokko..
.....omkkkkkko..
.....okkkkkro...
......okkkko....
.......okko.....
""", 16, 10)

# Pigtail variants, drawn behind the head. 'p' = hair tie.
PIGTAIL = {
    "down": grid("""
................
................
................
...p............
..om............
..om............
..om............
...o............
................
................
""", 16, 10),
    "mid": grid("""
................
................
................
..op............
.omm............
.oo.............
................
................
................
................
""", 16, 10),
    "up": grid("""
................
..oo............
.omo............
.omp............
..o.............
................
................
................
................
................
""", 16, 10),
}

MIA_BODY = grid("""
......opppo.....
.....opppppo....
....okpppppko...
....okpppppko...
.....opppppo....
....opppppppo...
....ooooooooo...
""", 16, 7)

MIA_BODY_ARMS_UP = grid("""
...ok.opppo.ko..
...okopppppoko..
....oopppppoo...
.....opppppo....
.....opppppo....
....opppppppo...
....ooooooooo...
""", 16, 7)

LEGS = {
    "stride": grid("""
......ok..ko....
.....ok....ko...
.....ok....ko...
....ok......ko..
....ok......ko..
...ooo......ooo.
................
""", 16, 7),
    "mid": grid("""
......ok.ko.....
......ok..ko....
.....ok...ko....
.....ok....ko...
.....ok....ko...
....ooo....ooo..
................
""", 16, 7),
    "pass": grid("""
......okko......
......okko......
......okko......
......okko......
......okko......
.....oooooo.....
................
""", 16, 7),
    "tuck": grid("""
......ok.ko.....
......okkko.....
.......okkko....
........okko....
.......ooo......
................
................
""", 16, 7),
    "dangle": grid("""
......ok.ko.....
......ok.ko.....
......ok.ko.....
......ok..ko....
.....ok...ko....
.....oo...oo....
................
""", 16, 7),
}


def mia_frame(pigtail, legs, body=MIA_BODY, bob=0):
    g = blank(16, 24)
    paste(g, PIGTAIL[pigtail], 0, bob)
    paste(g, MIA_HEAD, 0, bob)
    paste(g, body, 0, 10 + bob)
    paste(g, LEGS[legs], 0, 17)
    return g


MIA_BALL = grid("""
................
................
................
................
................
................
....oooooo......
...ommmmmmo.....
..ommmmmmkko....
..ommmkkkoko....
..omkkkkkkko....
..okpppppppko...
..okpppppppko...
...okkpppkko....
....ooooooo.....
................
................
................
................
................
................
................
................
................
""", 16, 24)

MIA_SLIDE = grid("""
................
................
................
................
................
................
................
................
................
................
................
................
.oo.oooo........
.omommmmo.......
..oommmkko......
...ommkkokko....
...omkkkkkko....
....okkkkro.....
....oppppppo....
...okpppppppoo..
....opppppppkkko
.....ooooooookko
............oooo
................
""", 16, 24)


def mia_frames():
    run = [
        mia_frame("mid", "stride", bob=0),
        mia_frame("down", "mid", bob=1),
        mia_frame("mid", "pass", bob=1),
        mia_frame("up", "stride", bob=0),
        mia_frame("mid", "mid", bob=1),
        mia_frame("down", "pass", bob=1),
    ]
    jump_up = mia_frame("down", "tuck")
    fall = mia_frame("up", "dangle")
    spin = [jump_up, MIA_BALL, flip(jump_up), flip(MIA_BALL)]
    slide2 = [row[:] for row in MIA_SLIDE]
    slide2[22][0] = LEGEND["w"]   # dust puff
    slide2[21][1] = LEGEND["w"]
    hurt = mia_frame("up", "dangle", body=MIA_BODY_ARMS_UP)
    hurt[5][10] = LEGEND["o"]     # squeezed eye
    hurt[5][9] = LEGEND["o"]
    # order matches game/anim.h
    return run + [jump_up, fall] + spin + [MIA_SLIDE, slide2, hurt]


# ----------------------------------------------------------------------------
# Icons (pickups and hazards are in art/objects.py)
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


# ----------------------------------------------------------------------------
# Tiles (16x16). Frame index = tile id; 0 is the empty tile.
# ----------------------------------------------------------------------------
def tiles():
    rnd = random.Random(7)
    T = []
    T.append(blank(16, 16))                              # 0 empty

    def soil():
        g = blank(16, 16)
        for y in range(16):
            for x in range(16):
                g[y][x] = LEGEND["S"] if rnd.random() < 0.12 else LEGEND["s"]
        return g

    def grass_top(g, left=False, right=False):
        for x in range(16):
            depth = 4 + (1 if (x * 7) % 5 == 0 else 0)
            for y in range(depth):
                g[y][x] = LEGEND["g"] if y < depth - 1 else LEGEND["D"]
            if x % 4 == 1:
                g[0][x] = LEGEND["D"]
        if left:
            for y in range(16):
                g[y][0] = LEGEND["o"]
        if right:
            for y in range(16):
                g[y][15] = LEGEND["o"]
        for x in range(16):
            if g[0][x] != LEGEND["o"]:
                pass
        return g

    T.append(grass_top(soil()))                          # 1 grass top
    T.append(soil())                                     # 2 soil fill
    plat = blank(16, 16)                                 # 3 platform (leafy log)
    for y in range(0, 8):
        for x in range(16):
            if y == 0 or y == 7:
                plat[y][x] = LEGEND["o"]
            elif y < 3:
                plat[y][x] = LEGEND["g"] if (x + y) % 3 else LEGEND["D"]
            else:
                plat[y][x] = LEGEND["s"] if (x % 6) else LEGEND["S"]
    T.append(plat)
    T.append(grass_top(soil(), left=True))               # 4 grass top, left edge
    T.append(grass_top(soil(), right=True))              # 5 grass top, right edge
    pl = [r[:] for r in plat]                            # 6 platform left end
    for y in range(8):
        pl[y][0] = LEGEND["o"]
    pr = [r[:] for r in plat]                            # 7 platform right end
    for y in range(8):
        pr[y][15] = LEGEND["o"]
    T.append(pl)
    T.append(pr)
    sl = soil()                                          # 8 soil, left edge
    for y in range(16):
        sl[y][0] = LEGEND["o"]
    sr = soil()                                          # 9 soil, right edge
    for y in range(16):
        sr[y][15] = LEGEND["o"]
    T.append(sl)
    T.append(sr)
    return T


# ----------------------------------------------------------------------------
# Parallax layers
# ----------------------------------------------------------------------------
def far_hills():
    w, h = 160, 40
    g = blank(w, h)
    for x in range(w):
        t = x / w * 2 * math.pi
        top = int(18 + 7 * math.sin(t) + 4 * math.sin(3 * t + 1) + 2 * math.sin(7 * t))
        for y in range(max(0, top), h):
            shade = (y - top) > 6 and ((x // 2 + y) % 5 == 0)
            g[y][x] = LEGEND["H"] if shade or y == top else LEGEND["h"]
    return g


def mid_hedge():
    w, h = 160, 24
    g = blank(w, h)
    rnd = random.Random(3)
    for x in range(w):
        t = x / w * 2 * math.pi
        top = int(8 + 3 * math.sin(4 * t) + 2 * math.sin(10 * t + 0.5))
        for y in range(max(0, top), h):
            g[y][x] = LEGEND["D"] if (y == top or (x + y) % 7 == 0) else LEGEND["g"]
    for _ in range(14):   # little strawberries in the hedge
        x, y = rnd.randrange(2, w - 2), rnd.randrange(12, h - 2)
        g[y][x] = LEGEND["r"]
        g[y][x + 1] = LEGEND["r"]
        g[y + 1][x] = LEGEND["R"]
        g[y - 1][x] = LEGEND["g"]
    return g


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="*", help="regenerate only these asset names")
    args = ap.parse_args()

    jobs = {
        "mia":         (lambda: mia_frames(), "sprites"),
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
    }
    for name, (make, sub, bank) in banked.items():
        if args.only and name not in args.only:
            continue
        path, w, h, n = common.save(name, make(), sub, bank)
        print(f"{os.path.relpath(path, ROOT)}: {n} x {w}x{h} (bank {bank})")


if __name__ == "__main__":
    sys.exit(main())
