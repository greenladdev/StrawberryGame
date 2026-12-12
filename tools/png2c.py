#!/usr/bin/env python3
"""Converts indexed PNGs + bank palettes into C++ data for the game.

    python3 tools/png2c.py            # writes src/assets/assets.{h,cpp}

Inputs:  assets_src/assets.json (image list), assets_src/palettes.json (banks)
Rules:   images are palette ('P') PNGs using indices 0..15 only (0 is
         transparent); each frame's width must be even; the sheet must be a
         whole number of frames. Each image names a palette bank (0-15,
         default 0) and may be enlarged at build time with "scale".
         palettes.json lists banks; each bank gives 16 colours either for
         every setting ("all") or per setting ("settings").
"""
import json
import os
import re
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets_src")
OUT = os.path.join(ROOT, "src", "assets")
BANK_SIZE = 16
BANK_COUNT = 16


class AssetError(Exception):
    pass


def rgb565(hexstr):
    if not re.fullmatch(r"#[0-9a-fA-F]{6}", str(hexstr)):
        raise AssetError(f"colour {hexstr!r} is not of the form #rrggbb")
    r, g, b = int(hexstr[1:3], 16), int(hexstr[3:5], 16), int(hexstr[5:7], 16)
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def load_image(src, entry):
    path = os.path.join(src, entry["file"])
    img = Image.open(path)
    if img.mode != "P":
        raise AssetError(f"{entry['file']}: must be an indexed (palette) PNG, got mode {img.mode}")
    scale = entry.get("scale", 1)
    if not isinstance(scale, int) or isinstance(scale, bool) or scale < 1:
        raise AssetError(f"{entry['file']}: scale must be a positive whole number, got {scale!r}")
    if scale != 1:
        img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
    fw, fh = entry["frame_w"] * scale, entry["frame_h"] * scale
    if fw % 2:
        raise AssetError(f"{entry['file']}: frame width {fw} must be even")
    if img.height != fh:
        raise AssetError(f"{entry['file']}: height {img.height} != frame_h {fh}")
    if img.width % fw:
        raise AssetError(f"{entry['file']}: width {img.width} is not a multiple of frame_w {fw}")
    frames = img.width // fw
    if "frames" in entry and frames != entry["frames"]:
        raise AssetError(f"{entry['file']}: has {frames} frames, assets.json says {entry['frames']}")
    if frames > 255:
        raise AssetError(f"{entry['file']}: too many frames ({frames})")
    px = img.load()
    data = bytearray()
    for f in range(frames):
        nib = []
        for y in range(fh):
            for x in range(fw):
                v = px[f * fw + x, y]
                if v > 15:
                    raise AssetError(
                        f"{entry['file']}: pixel ({f * fw + x},{y}) uses palette index {v}; only 0-15 allowed")
                nib.append(v)
        for i in range(0, len(nib), 2):
            data.append((nib[i] << 4) | nib[i + 1])
    return fw, fh, frames, data


def bank_palettes(pals):
    """Returns {setting: [256 hex colours]} and the set of defined banks."""
    order = pals["order"]
    full = {s: ["#000000"] * (BANK_SIZE * BANK_COUNT) for s in order}
    defined = set()
    for b in pals["banks"]:
        n = b["bank"]
        if not 0 <= n < BANK_COUNT:
            raise AssetError(f"bank {n}: must be 0-{BANK_COUNT - 1}")
        if n in defined:
            raise AssetError(f"bank {n} is defined twice in palettes.json")
        defined.add(n)
        for s in order:
            if "all" in b:
                cols = b["all"]
            elif s in b.get("settings", {}):
                cols = b["settings"][s]
            else:
                raise AssetError(f"bank {n} ({b.get('name', '')}): no colours for setting '{s}'")
            if len(cols) != BANK_SIZE:
                raise AssetError(f"bank {n} ({b.get('name', '')}), setting '{s}': needs 16 colours, has {len(cols)}")
            full[s][n * BANK_SIZE:(n + 1) * BANK_SIZE] = cols
    return full, defined


def check_font_chars(file, chars):
    """Font characters: printable ASCII, no space or lower case (drawn specially), no repeats."""
    seen = set()
    for ch in chars:
        if not (" " < ch <= "~"):
            raise AssetError(f"{file}: font chars must be printable ASCII, got {ch!r}"
                             + (" (space is drawn by the game, not the sheet)" if ch == " " else ""))
        if ch.islower():
            raise AssetError(f"{file}: font chars can't be lower case ({ch!r}); lower case draws as upper")
        if ch in seen:
            raise AssetError(f"{file}: font char {ch!r} appears twice")
        seen.add(ch)


def glyph_widths(data, w, h, frames):
    """Rightmost non-empty column + 1 for each frame of packed 4bpp data (0 if empty)."""
    out = []
    fb = (w * h + 1) // 2
    for f in range(frames):
        right = 0
        for y in range(h):
            for x in range(w):
                i = y * w + x
                b = data[f * fb + (i >> 1)]
                v = (b & 0x0F) if (i & 1) else (b >> 4)
                if v and x + 1 > right:
                    right = x + 1
        out.append(right)
    return out


def build(src, out):
    with open(os.path.join(src, "assets.json")) as f:
        manifest = json.load(f)
    with open(os.path.join(src, "palettes.json")) as f:
        pals = json.load(f)
    full, defined = bank_palettes(pals)
    order = pals["order"]

    os.makedirs(out, exist_ok=True)
    h = ["// GENERATED by tools/png2c.py - do not edit.", "#pragma once",
         '#include "gfx/image.h"', '#include "gfx/palette.h"', "", "namespace assets {", ""]
    c = ["// GENERATED by tools/png2c.py - do not edit.", '#include "assets.h"', "",
         "namespace assets {", ""]

    total = 0
    for e in manifest["images"]:
        bank = e.get("bank", 0)
        if bank not in defined:
            raise AssetError(f"{e['file']}: uses bank {bank}, which palettes.json doesn't define")
        w, hh, n, data = load_image(src, e)
        total += len(data)
        name = e["name"]
        h.append(f"extern const gfx::Image4 {name};   // {n} x {w}x{hh}, bank {bank}")
        h.append(f"constexpr int {name}_w = {w}, {name}_h = {hh}, {name}_frames = {n};")
        c.append(f"static const uint8_t {name}_data[{len(data)}] = {{")
        for i in range(0, len(data), 24):
            c.append("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 24]) + ",")
        c.append("};")
        c.append(f"const gfx::Image4 {name} = {{{w}, {hh}, {n}, {bank}, {name}_data}};")
        if "chars" in e:
            chars = e["chars"]
            if len(chars) != n:
                raise AssetError(f"{e['file']}: {len(chars)} chars but {n} frames")
            check_font_chars(e["file"], chars)
            widths = glyph_widths(data, w, hh, n)
            for ch, gw in zip(chars, widths):
                if gw == 0:
                    raise AssetError(f"{e['file']}: glyph {ch!r} is empty")
            h.append(f"extern const uint8_t {name}_widths[{n}];")
            h.append(f"extern const char {name}_chars[];")
            c.append(f"const uint8_t {name}_widths[{n}] = {{{', '.join(str(x) for x in widths)}}};")
            esc = chars.replace("\\", "\\\\").replace('"', '\\"')
            c.append(f'const char {name}_chars[] = "{esc}";')
        c.append("")

    h += ["", f"constexpr int kSettingCount = {len(order)};"]
    h.append("enum Setting : uint8_t { " + ", ".join(f"kSetting_{s}" for s in order) + " };")
    h.append("extern const gfx::Palette kSettingPalettes[kSettingCount];   // 16 banks x 16 colours")
    h.append("extern const char* const kSettingNames[kSettingCount];")
    c.append("const gfx::Palette kSettingPalettes[kSettingCount] = {")
    for s in order:
        c.append(f"    {{{{{', '.join(f'0x{rgb565(x):04x}' for x in full[s])}}}}},   // {s}")
    c.append("};")
    c.append("const char* const kSettingNames[kSettingCount] = {" +
             ", ".join(f'"{s.upper()}"' for s in order) + "};")
    h += ["", "}  // namespace assets", ""]
    c += ["", "}  // namespace assets", ""]

    for fname, lines in (("assets.h", h), ("assets.cpp", c)):
        path = os.path.join(out, fname)
        text = "\n".join(lines)
        if not os.path.exists(path) or open(path).read() != text:
            with open(path, "w") as f:
                f.write(text)
    return len(manifest["images"]), total, len(order)


def main():
    n, total, settings = build(SRC, OUT)
    print(f"png2c: {n} images, {total} bytes, {settings} palettes")


if __name__ == "__main__":
    try:
        main()
    except AssetError as e:
        print(f"png2c: ERROR: {e}", file=sys.stderr)
        sys.exit(1)
