#!/usr/bin/env python3
"""Generates the art as indexed PNGs in assets_src/.

    python3 tools/make_placeholder_art.py                 # every image
    python3 tools/make_placeholder_art.py --only mia seed  # just these

All art is drawn at screen resolution by the generators in tools/art/, each
in its own palette bank.

The PNGs it writes are the real source assets. Once you repaint a file in a
pixel editor (Aseprite, Piskel, LibreSprite), leave its name out of --only so
this script doesn't overwrite it.
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art import backgrounds, common, font, logo, mia, objects, ui  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", nargs="*", help="regenerate only these asset names")
    args = ap.parse_args()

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
        "card":       (lambda: ui.card(), "ui", 12),
        "card_vine":  (lambda: ui.card_vine(), "ui", 12),
        "button":     (lambda: ui.button(), "ui", 12),
        "pill":       (lambda: ui.pill(), "ui", 12),
        "icons":      (lambda: ui.icons(), "ui", 12),
        "hud_bar":    (lambda: [ui.hud_bar()], "ui", 12),
        "cal_target": (lambda: ui.cal_target(), "ui", 12),
        "logo":         (lambda: [logo.logo()], "ui", 14),
        "logo_berry":   (lambda: [logo.logo_berry()], "ui", 14),
        "logo_sparkle": (lambda: logo.logo_sparkle(), "ui", 14),
    }
    for name, (make, sub, bank) in banked.items():
        if args.only and name not in args.only:
            continue
        path, w, h, n = common.save(name, make(), sub, bank)
        print(f"{os.path.relpath(path, ROOT)}: {n} x {w}x{h} (bank {bank})")


if __name__ == "__main__":
    sys.exit(main())
