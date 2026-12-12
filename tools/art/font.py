"""The game's two fonts as 4bpp glyph sheets (palette bank 13).

Each glyph is drawn as an ASCII mask of its fill ('#' = fill, '.' = empty).
The sheet builder then shades the fill light to dark from top to bottom
(colours 1 -> 2 -> 3) and wraps it in a 1 px outline (colour 15), so every
glyph gets the same rounded, chunky, outlined look.

Only colours 1-3 and 15 are used: the game draws gold and red text by
shifting 1-3 to 4-6 or 7-9 (see src/gfx/font.h).

Glyphs sit left-aligned in their cell with the outline in column 0;
tools/png2c.py measures each glyph's width from its rightmost pixel.
Digits are tabular: the game advances every digit by the width of '0', so
no digit is wider than '0' and narrow ones (1) fill that width themselves.
"""
from .common import blank, grid as _grid

CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'!-=.,:/?%()"
OUTLINE = 15
_LEGEND = {".": 0, "#": 1}


def _mask(text):
    rows = [r.strip() for r in text.strip("\n").split("\n")]
    return _grid(text, _LEGEND, len(rows[0]), len(rows))


# --------------------------------------------------------------------------
# Regular: 7 px tall caps with 2 px stems.
# --------------------------------------------------------------------------
_REGULAR = {
    "A": """
.####.
##..##
##..##
######
##..##
##..##
##..##
""",
    "B": """
#####.
##..##
##..##
#####.
##..##
##..##
#####.
""",
    "C": """
.####.
##..##
##....
##....
##....
##..##
.####.
""",
    "D": """
####..
##.##.
##..##
##..##
##..##
##.##.
####..
""",
    "E": """
#####
##...
##...
####.
##...
##...
#####
""",
    "F": """
#####
##...
##...
####.
##...
##...
##...
""",
    "G": """
.####.
##..##
##....
##.###
##..##
##..##
.####.
""",
    "H": """
##..##
##..##
##..##
######
##..##
##..##
##..##
""",
    "I": """
####
.##.
.##.
.##.
.##.
.##.
####
""",
    "J": """
....##
....##
....##
....##
##..##
##..##
.####.
""",
    "K": """
##..##
##.##.
####..
###...
####..
##.##.
##..##
""",
    "L": """
##...
##...
##...
##...
##...
##...
#####
""",
    "M": """
##...##
###.###
#######
##.#.##
##...##
##...##
##...##
""",
    "N": """
##..##
###.##
###.##
######
##.###
##.###
##..##
""",
    "O": """
.####.
##..##
##..##
##..##
##..##
##..##
.####.
""",
    "P": """
#####.
##..##
##..##
#####.
##....
##....
##....
""",
    "Q": """
.####..
##..##.
##..##.
##..##.
##..##.
##.###.
.######
""",
    "R": """
#####.
##..##
##..##
#####.
####..
##.##.
##..##
""",
    "S": """
.####.
##..##
##....
.####.
....##
##..##
.####.
""",
    "T": """
######
..##..
..##..
..##..
..##..
..##..
..##..
""",
    "U": """
##..##
##..##
##..##
##..##
##..##
##..##
.####.
""",
    "V": """
##..##
##..##
##..##
##..##
.####.
.####.
..##..
""",
    "W": """
##...##
##...##
##...##
##.#.##
#######
###.###
##...##
""",
    "X": """
##..##
##..##
.####.
..##..
.####.
##..##
##..##
""",
    "Y": """
##..##
##..##
.####.
..##..
..##..
..##..
..##..
""",
    "Z": """
######
....##
...##.
..##..
.##...
##....
######
""",
    "0": """
.####.
##..##
##.###
######
###.##
##..##
.####.
""",
    "1": """
.###..
####..
..##..
..##..
..##..
..##..
######
""",
    "2": """
.####.
##..##
....##
...##.
..##..
.##...
######
""",
    "3": """
.####.
##..##
....##
..###.
....##
##..##
.####.
""",
    "4": """
...##.
..###.
.####.
##.##.
######
...##.
...##.
""",
    "5": """
######
##....
#####.
....##
....##
##..##
.####.
""",
    "6": """
.####.
##....
##....
#####.
##..##
##..##
.####.
""",
    "7": """
######
....##
...##.
..##..
..##..
..##..
..##..
""",
    "8": """
.####.
##..##
##..##
.####.
##..##
##..##
.####.
""",
    "9": """
.####.
##..##
##..##
.#####
....##
....##
.####.
""",
    "'": """
##
##
#.
""",
    "!": """
##
##
##
##
##
..
##
""",
    "-": """
....
....
....
####
""",
    "=": """
....
....
####
....
####
""",
    ".": """
..
..
..
..
..
##
##
""",
    ",": """
..
..
..
..
..
##
##
#.
""",
    ":": """
..
##
##
..
..
##
##
""",
    "/": """
...##
...##
..##.
..##.
.##..
.##..
##...
""",
    "?": """
.####.
##..##
....##
..###.
..##..
......
..##..
""",
    "%": """
##...##
##..##.
...##..
..##...
.##....
.##..##
##...##
""",
    "(": """
.##
##.
##.
##.
##.
##.
.##
""",
    ")": """
##.
.##
.##
.##
.##
.##
##.
""",
}


def _shade_regular(mask):
    """Rows of a 7 px glyph: 2 light, 3 mid, 2 shade (descenders shade)."""
    out = []
    for y, row in enumerate(mask):
        c = 1 if y < 2 else 2 if y < 5 else 3
        out.append([c if v else 0 for v in row])
    return out


def _outline(cell):
    """Colour 15 around the fill (4-connected, so outer corners stay round)."""
    h, w = len(cell), len(cell[0])
    out = [row[:] for row in cell]
    for y in range(h):
        for x in range(w):
            if cell[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h and cell[ny][nx] not in (0, OUTLINE):
                    out[y][x] = OUTLINE
                    break
    return out


def _build(glyphs, shade, cw, ch, top):
    frames = []
    for c in CHARS:
        m = _mask(glyphs[c])
        filled = shade(m)
        cell = blank(cw, ch)
        for y, row in enumerate(filled):
            for x, v in enumerate(row):
                assert 1 + x < cw - 1 and top + y < ch - 1, f"glyph {c!r} too big"
                cell[top + y][1 + x] = v
        cell = _outline(cell)
        # left-align: corner rounding can empty a glyph's first column
        left = min(x for row in cell for x, v in enumerate(row) if v)
        frames.append([row[left:] + [0] * left for row in cell])
    return frames


def regular():
    """10x12 cells: fill rows 2-8 (comma to row 9), outline rows 1-9."""
    return _build(_REGULAR, _shade_regular, 10, 12, 2)


# --------------------------------------------------------------------------
# Heading: 14 px tall caps, 4 px stems. Most glyphs are the regular masks
# doubled with Scale2x and then corner-rounded; the few whose diagonals don't
# survive that are drawn by hand in _HEADING. Shading adds a light edge along
# the top and left of each stroke and darkens the lower third.
# --------------------------------------------------------------------------
def _scale2x(m):
    """EPX/Scale2x: doubles a mask, rounding diagonal steps."""
    h, w = len(m), len(m[0])

    def at(x, y):
        return m[y][x] if 0 <= x < w and 0 <= y < h else 0

    out = blank(w * 2, h * 2)
    for y in range(h):
        for x in range(w):
            p = at(x, y)
            a, b, c, d = at(x, y - 1), at(x + 1, y), at(x - 1, y), at(x, y + 1)
            e0 = e1 = e2 = e3 = p
            if c == a and c != d and a != b:
                e0 = a
            if a == b and a != c and b != d:
                e1 = b
            if d == c and d != b and c != a:
                e2 = c
            if b == d and b != a and d != c:
                e3 = d
            out[2 * y][2 * x], out[2 * y][2 * x + 1] = e0, e1
            out[2 * y + 1][2 * x], out[2 * y + 1][2 * x + 1] = e2, e3
    return out


def _shade_heading(mask):
    """Top/left edge highlight (1), body 2, lower third 3."""
    h = len(mask)
    out = []
    for y, row in enumerate(mask):
        line = []
        for x, v in enumerate(row):
            if not v:
                line.append(0)
                continue
            up = mask[y - 1][x] if y > 0 else 0
            left = row[x - 1] if x > 0 else 0
            if y >= 10:
                c = 3
            elif not up or (not left and y < 10):
                c = 1
            else:
                c = 2
            line.append(c)
        out.append(line)
    return out


# Glyphs whose diagonals don't survive the 2x scale are drawn by hand.
_HEADING = {
    "K": """
####....####
####...####.
####..####..
####.####...
########....
#######.....
######......
######......
#######.....
########....
####.####...
####..####..
####...####.
####....####
""",
    "Q": """
....####.....
..########...
.###....###..
.###....###..
####....####.
####....####.
####....####.
####....####.
####.##.####.
####.#######.
.###..#####..
.###...#####.
..###########
....####..###
""",
    "4": """
.....#####..
....######..
...#######..
..####.####.
..###..####.
.###...####.
.###...####.
############
############
.......####.
.......####.
.......####.
.......####.
........##..
""",
}


def _heading_glyphs():
    g = {}
    for c in CHARS:
        if c in _HEADING:
            g[c] = _HEADING[c]
        else:
            m = _scale2x(_mask(_REGULAR[c]))
            g[c] = "\n".join("".join("#" if v else "." for v in r) for r in m)
    return g


def _round_corners(m):
    """Clips each convex corner pixel so stroke ends and bends look round."""
    h, w = len(m), len(m[0])

    def at(x, y):
        return m[y][x] if 0 <= x < w and 0 <= y < h else 0

    out = [row[:] for row in m]
    for y in range(h):
        for x in range(w):
            if not m[y][x]:
                continue
            for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
                outside = not at(x + dx, y) and not at(x, y + dy) and not at(x + dx, y + dy)
                # a real corner: both edges run straight on past it ...
                straight = not at(x + dx, y - dy) and not at(x - dx, y + dy)
                # ... and the stroke is thick there, so thin parts keep their weight
                inside = at(x - dx, y) and at(x, y - dy) and at(x - dx, y - dy)
                if outside and straight and inside:
                    out[y][x] = 0
    return out


def _shade_heading_round(mask):
    return _shade_heading(_round_corners(mask))


def heading():
    """16x20 cells: fill rows 3-16 (comma lower), outline rows 2-17."""
    return _build(_heading_glyphs(), _shade_heading_round, 16, 20, 3)
