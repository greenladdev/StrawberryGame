"""Tests for png2c.py. Run: python3 -m unittest discover -s tools -p "test_*.py" -v"""
import json
import os
import sys
import tempfile
import unittest

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import png2c  # noqa: E402

GARDEN = ["#000000"] + ["#%02x0000" % (i * 16) for i in range(1, 16)]


def palettes(banks, order=("garden", "field", "greenhouse", "sunset")):
    return {"order": list(order), "banks": banks}


def bank(n, **kw):
    b = {"bank": n, "name": f"b{n}"}
    b.update(kw)
    return b


class Png2cTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.src = os.path.join(self.tmp.name, "assets_src")
        self.out = os.path.join(self.tmp.name, "out")
        os.makedirs(os.path.join(self.src, "sprites"))

    def tearDown(self):
        self.tmp.cleanup()

    def png(self, name, w, h, pixels=None, mode="P"):
        img = Image.new(mode, (w, h), 0)
        if mode == "P":
            img.putpalette([0] * 768)
        if pixels:
            for (x, y), v in pixels.items():
                img.putpixel((x, y), v)
        img.save(os.path.join(self.src, "sprites", name))

    def write(self, images, pals):
        with open(os.path.join(self.src, "assets.json"), "w") as f:
            json.dump({"images": images}, f)
        with open(os.path.join(self.src, "palettes.json"), "w") as f:
            json.dump(pals, f)

    def build(self):
        png2c.build(self.src, self.out)
        with open(os.path.join(self.out, "assets.cpp")) as f:
            return f.read()

    def test_packs_bank_and_scale(self):
        self.png("a.png", 2, 1, {(0, 0): 3, (1, 0): 4})
        self.write([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1,
                     "bank": 2, "scale": 2}],
                   palettes([bank(2, all=GARDEN)]))
        cpp = self.build()
        self.assertIn("const gfx::Image4 a = {4, 2, 1, 2, a_data};", cpp)
        self.assertIn("0x33, 0x44, 0x33, 0x44", cpp)

    def test_bank_colours_land_at_bank_times_16(self):
        self.png("a.png", 2, 1)
        self.write([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1, "bank": 1}],
                   palettes([bank(1, all=GARDEN)]))
        cpp = self.build()
        garden = cpp.split("kSettingPalettes")[1].split("// garden")[0]
        entries = [x.strip() for x in garden.split("{{")[1].split("}}")[0].split(",")]
        self.assertEqual(256, len(entries))
        self.assertEqual("0x0000", entries[16])
        self.assertEqual(f"0x{png2c.rgb565(GARDEN[15]):04x}", entries[31])
        self.assertEqual("0x0000", entries[32])

    def test_per_setting_palettes(self):
        self.png("a.png", 2, 1)
        sunset = list(GARDEN)
        sunset[1] = "#ffffff"
        self.write([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1}],
                   palettes([bank(0, settings={"garden": GARDEN, "field": GARDEN,
                                               "greenhouse": GARDEN, "sunset": sunset})]))
        cpp = self.build()
        self.assertIn("0xffff", cpp.split("// greenhouse")[1])

    def errors(self, images, pals, needle):
        self.write(images, pals)
        with self.assertRaises(png2c.AssetError) as cm:
            png2c.build(self.src, self.out)
        self.assertIn(needle, str(cm.exception))

    def test_rejects_index_above_15(self):
        self.png("a.png", 2, 1, {(0, 0): 16})
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1}],
                    palettes([bank(0, all=GARDEN)]), "palette index 16")

    def test_rejects_rgb_png(self):
        self.png("a.png", 2, 1, mode="RGB")
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1}],
                    palettes([bank(0, all=GARDEN)]), "indexed")

    def test_rejects_size_mismatch(self):
        self.png("a.png", 6, 2)
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 4, "frame_h": 2}],
                    palettes([bank(0, all=GARDEN)]), "not a multiple of frame_w")

    def test_rejects_unknown_bank(self):
        self.png("a.png", 2, 1)
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1, "bank": 9}],
                    palettes([bank(0, all=GARDEN)]), "bank 9")

    def test_rejects_missing_setting(self):
        self.png("a.png", 2, 1)
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1}],
                    palettes([bank(0, settings={"garden": GARDEN, "field": GARDEN,
                                                "greenhouse": GARDEN})]), "sunset")

    def test_rejects_wrong_colour_count(self):
        self.png("a.png", 2, 1)
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1}],
                    palettes([bank(0, all=GARDEN[:12])]), "16 colours")

    def test_rejects_wrong_frame_count(self):
        self.png("a.png", 4, 1)
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1, "frames": 3}],
                    palettes([bank(0, all=GARDEN)]), "has 2 frames, assets.json says 3")

    def test_rejects_bad_scale(self):
        self.png("a.png", 2, 1)
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1, "scale": 0}],
                    palettes([bank(0, all=GARDEN)]), "scale")

    def test_rejects_malformed_colour(self):
        self.png("a.png", 2, 1)
        cols = list(GARDEN)
        cols[3] = "#12345"
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1}],
                    palettes([bank(0, all=cols)]), "#12345")

    def test_header_has_size_constants(self):
        self.png("a.png", 4, 3)
        self.write([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 3, "frames": 2}],
                   palettes([bank(0, all=GARDEN)]))
        png2c.build(self.src, self.out)
        with open(os.path.join(self.out, "assets.h")) as f:
            hdr = f.read()
        self.assertIn("constexpr int a_w = 2, a_h = 3, a_frames = 2;", hdr)

    def test_font_sheet_emits_widths_and_chars(self):
        # two 4x2 cells: 'A' uses columns 0-2, 'B' uses column 0 only
        self.png("f.png", 8, 2, {(0, 0): 1, (2, 1): 1, (4, 0): 1})
        self.write([{"name": "f", "file": "sprites/f.png", "frame_w": 4, "frame_h": 2,
                     "frames": 2, "chars": "AB"}],
                   palettes([bank(0, all=GARDEN)]))
        cpp = self.build()
        self.assertIn("const uint8_t f_widths[2] = {3, 1};", cpp)
        self.assertIn('const char f_chars[] = "AB";', cpp)
        with open(os.path.join(self.out, "assets.h")) as fh:
            hdr = fh.read()
        self.assertIn("extern const uint8_t f_widths[2];", hdr)
        self.assertIn("extern const char f_chars[];", hdr)

    def test_font_sheet_rejects_char_count_mismatch(self):
        self.png("f.png", 8, 2)
        self.errors([{"name": "f", "file": "sprites/f.png", "frame_w": 4, "frame_h": 2,
                      "chars": "ABC"}],
                    palettes([bank(0, all=GARDEN)]), "3 chars but 2 frames")

    def test_font_chars_must_be_unique_printable_upper_ascii(self):
        for chars, needle in (("A ", "space"), ("Aa", "lower"), ("AA", "twice"), ("A\u00e9", "printable ASCII")):
            self.png("f.png", 8, 2, {(0, 0): 1, (4, 0): 1})
            self.errors([{"name": "f", "file": "sprites/f.png", "frame_w": 4, "frame_h": 2,
                          "chars": chars}],
                        palettes([bank(0, all=GARDEN)]), needle)

    def test_font_rejects_empty_glyph(self):
        self.png("f.png", 8, 2, {(0, 0): 1})
        self.errors([{"name": "f", "file": "sprites/f.png", "frame_w": 4, "frame_h": 2,
                      "chars": "AB"}],
                    palettes([bank(0, all=GARDEN)]), "'B' is empty")

    def test_font_chars_are_escaped(self):
        self.png("f.png", 8, 2, {(0, 0): 1, (4, 0): 1})
        self.write([{"name": "f", "file": "sprites/f.png", "frame_w": 4, "frame_h": 2,
                     "chars": "\\\""}],
                   palettes([bank(0, all=GARDEN)]))
        self.assertIn('const char f_chars[] = "\\\\\\"";', self.build())

    def test_rejects_duplicate_bank(self):
        self.png("a.png", 2, 1)
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1}],
                    palettes([bank(0, all=GARDEN), bank(0, all=GARDEN)]), "defined twice")


if __name__ == "__main__":
    unittest.main()
