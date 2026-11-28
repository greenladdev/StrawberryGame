#!/usr/bin/env python3
"""Converts ASCII level chunks (assets_src/chunks/*.txt) to C++ data.

    python3 tools/chunk2c.py          # writes src/assets/chunks.{h,cpp}

Each chunk must cross safely (tools/fairness.py) at every speed it can appear
at, otherwise the build fails. Pairs of chunks whose ground heights differ
are checked across the join; the ones that pass go in the allowed-neighbour
table the generator uses.
"""
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fairness  # noqa: E402

ROOT = fairness.ROOT
SRC = os.path.join(ROOT, "assets_src", "chunks")
OUT = os.path.join(ROOT, "src", "assets")
ROWS = fairness.ROWS
MIN_W, MAX_W = 8, 24
RUNWAY = 2
MAX_HAZARDS_PER_16 = 8

ENTITY_CHARS = {"*": "Seed", "S": "Strawberry", "G": "Golden",
                "s": "Slug", "b": "Bird", "^": "Bramble", "~": "Puddle", "v": "Vine",
                "e": "Beetle", "z": "Bee", "d": "Dragonfly"}
HAZARDS = {"s": "slug", "b": "bird", "^": "bramble", "~": "puddle", "v": "vine",
           "e": "beetle", "z": "bee", "d": "dragonfly"}
TILE_CHARS = {".": 0, "#": 1, "=": 2}   # empty, ground, platform


class ChunkError(Exception):
    pass


class Chunk:
    def __init__(self, name, tier, rows, path, line):
        self.name, self.tier, self.path, self.line = name, tier, path, line
        self.width = len(rows[0])
        self.kinds = [[0] * self.width for _ in range(ROWS)]
        self.ents = []   # (enum name, col, row)
        for r, row in enumerate(rows):
            for c, ch in enumerate(row):
                if ch in TILE_CHARS:
                    self.kinds[r][c] = TILE_CHARS[ch]
                elif ch in ENTITY_CHARS:
                    self.ents.append((ch, c, r))
                else:
                    raise ChunkError(f"{path}:{line + 1 + r}: column {c + 1}: unknown tile '{ch}'")
        self.entry = self.height_at(0)
        self.exit = self.height_at(self.width - 1)

    def height_at(self, c):
        """Ground height in rows, counting solid ground from the bottom up."""
        h = 0
        for r in range(ROWS - 1, -1, -1):
            if self.kinds[r][c] == 1:
                h += 1
            else:
                break
        return h

    def world(self, prefix=None):
        kinds = [[fairness.SOLID if k == 1 else fairness.ONEWAY if k == 2 else fairness.EMPTY
                  for k in row] for row in self.kinds]
        hazards = [(HAZARDS[ch], c, r) for (ch, c, r) in self.ents if ch in HAZARDS]
        left_h = self.entry
        if prefix is not None:
            # Join check: the previous chunk's runway (as plain ground) in front.
            pre = [[fairness.SOLID if r >= ROWS - prefix else fairness.EMPTY
                    for _ in range(RUNWAY + 1)] for r in range(ROWS)]
            kinds = [pre[r] + kinds[r] for r in range(ROWS)]
            hazards = [(t, c + RUNWAY + 1, r) for (t, c, r) in hazards]
            left_h = prefix
        return fairness.World(kinds, left_h, self.exit, hazards)

    def validate(self):
        where = f"{self.path}:{self.line} chunk '{self.name}'"
        if not (MIN_W <= self.width <= MAX_W):
            raise ChunkError(f"{where}: width {self.width} not in {MIN_W}..{MAX_W}")
        if not (0 <= self.tier <= 5):
            raise ChunkError(f"{where}: tier must be 0..5")
        if self.entry < 1 or self.exit < 1:
            raise ChunkError(f"{where}: must start and end on ground")
        for side, cols, h in (("start", range(RUNWAY), self.entry),
                              ("end", range(self.width - RUNWAY, self.width), self.exit)):
            for c in cols:
                if self.height_at(c) != h or any(self.kinds[r][c] == 2 for r in range(ROWS)):
                    raise ChunkError(f"{where}: needs {RUNWAY} flat ground columns at the {side}")
                if any(ec == c and ch in HAZARDS for (ch, ec, _) in self.ents):
                    raise ChunkError(f"{where}: no hazards allowed in the {side} runway")
        for (ch, c, r) in self.ents:
            if self.kinds[r][c] != 0:
                raise ChunkError(f"{where}: entity '{ch}' at col {c + 1} row {r + 1} overlaps a tile")
            if ch == "v" and (r + 1 >= ROWS or self.kinds[r + 1][c] != 1):
                raise ChunkError(f"{where}: vine at col {c + 1} row {r + 1} must be directly above ground")
            if ch in ("e", "z", "d"):
                self.validate_insect(where, HAZARDS[ch], c, r)
        nh = sum(1 for (ch, _, _) in self.ents if ch in HAZARDS)
        if nh * 16 > MAX_HAZARDS_PER_16 * self.width:
            raise ChunkError(f"{where}: too many hazards ({nh}) for its width")
        if self.tier == 0 and nh:
            raise ChunkError(f"{where}: tier-0 (start) chunks may not contain hazards")


    def validate_insect(self, where, name, c, r):
        """Insects stay inside their chunk (so the per-chunk fairness check
        holds) and don't move through tiles. Beetles and bees need ground
        (or a platform) under them the whole way."""
        n = fairness.INSECT_RANGE_COLS[name]
        if c - n < RUNWAY:
            raise ChunkError(f"{where}: {name} at col {c + 1} travels {n} tiles left, so it must be at "
                             f"col {RUNWAY + n + 1} or later to stay out of the start runway")
        for cc in range(c - n, c + 1):
            if self.kinds[r][cc] != 0:
                raise ChunkError(f"{where}: {name} at col {c + 1} row {r + 1}: its path is blocked at col {cc + 1}")
            if name != "dragonfly" and (r + 1 >= ROWS or self.kinds[r + 1][cc] == 0):
                raise ChunkError(f"{where}: {name} at col {c + 1} row {r + 1} needs ground under it"
                                 + (f" (missing at col {cc + 1})" if n else ""))
        if name == "bee":
            for rr in (r - 1, r - 2):   # room to rise
                if rr < 0 or self.kinds[rr][c] == 1:
                    raise ChunkError(f"{where}: bee at col {c + 1} row {r + 1} needs 2 empty rows above it")


def parse_file(path):
    chunks = []
    with open(path) as f:
        lines = [l.rstrip("\n") for l in f]
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        if not line or line.startswith(";"):
            i += 1
            continue
        m = re.match(r"@chunk\s+(\w+)\s+tier=(\d+)\s*$", line)
        if not m:
            raise ChunkError(f"{path}:{i + 1}: expected '@chunk <name> tier=<n>', got '{line}'")
        rows = [lines[j].strip() for j in range(i + 1, i + 1 + ROWS)]
        if len(rows) < ROWS or any(not r or r.startswith("@") for r in rows):
            raise ChunkError(f"{path}:{i + 1}: chunk '{m.group(1)}' must have {ROWS} rows")
        widths = {len(r) for r in rows}
        if len(widths) != 1:
            raise ChunkError(f"{path}:{i + 1}: chunk '{m.group(1)}' rows have different widths {sorted(widths)}")
        chunks.append(Chunk(m.group(1), int(m.group(2)), rows, path, i + 1))
        i += 1 + ROWS
    return chunks


def load_all():
    chunks = []
    for path in sorted(glob.glob(os.path.join(SRC, "*.txt"))):
        chunks += parse_file(path)
    names = [c.name for c in chunks]
    dup = {n for n in names if names.count(n) > 1}
    if dup:
        raise ChunkError(f"duplicate chunk names: {sorted(dup)}")
    return chunks


# ---------------------------------------------------------------------------
def autotile(ch):
    """Kinds -> tile ids (see src/game/world.h)."""
    W = ch.width
    k = ch.kinds

    def g(r, c):
        if c < 0:
            return 1 if r >= ROWS - ch.entry else 0
        if c >= W:
            return 1 if r >= ROWS - ch.exit else 0
        if r < 0 or r >= ROWS:
            return 0
        return k[r][c]

    out = [[0] * W for _ in range(ROWS)]
    for r in range(ROWS):
        for c in range(W):
            v = k[r][c]
            if v == 1:
                top = g(r - 1, c) != 1
                left, right = g(r, c - 1) != 1, g(r, c + 1) != 1
                if top:
                    out[r][c] = 4 if left and not right else 5 if right and not left else 1
                else:
                    out[r][c] = 8 if left and not right else 9 if right and not left else 2
            elif v == 2:
                left, right = g(r, c - 1) != 2, g(r, c + 1) != 2
                out[r][c] = 6 if left and not right else 7 if right and not left else 3
    return out


def main():
    chunks = load_all()
    for ch in chunks:
        ch.validate()
    if len(chunks) > 64:
        raise ChunkError("at most 64 chunks (neighbour table is a 64-bit mask)")
    starts = [c for c in chunks if c.tier == 0]
    if len(starts) != 1:
        raise ChunkError("exactly one tier-0 start chunk is required")

    failures = []
    for ch in chunks:
        ok, why = fairness.check_speeds(ch.world(), max(ch.tier, 1))
        if not ok:
            failures.append(f"{os.path.relpath(ch.path, ROOT)}:{ch.line} chunk '{ch.name}': {why}")
    if failures:
        raise ChunkError("unfair chunks:\n  " + "\n  ".join(failures))

    # Allowed neighbours: equal heights always join; otherwise check the join.
    allowed = {}
    for a in chunks:
        mask = 0
        for j, b in enumerate(chunks):
            if b.tier == 0:
                continue
            if a.exit == b.entry:
                mask |= 1 << j
            else:
                ok, _ = fairness.check_speeds(b.world(prefix=a.exit), max(a.tier, b.tier, 1))
                if ok:
                    mask |= 1 << j
        if mask == 0:
            raise ChunkError(f"chunk '{a.name}' has no chunk that can follow it")
        allowed[a.name] = mask

    h = ["// GENERATED by tools/chunk2c.py - do not edit.", "#pragma once",
         '#include "game/chunk.h"', "", "namespace assets {", "",
         f"constexpr int kChunkCount = {len(chunks)};",
         f"constexpr int kStartChunk = {chunks.index(starts[0])};",
         "extern const mia::Chunk kChunks[kChunkCount];",
         "// Bit j of kChunkNext[i] set => chunk j may follow chunk i.",
         "extern const uint64_t kChunkNext[kChunkCount];", "", "}  // namespace assets", ""]
    c = ["// GENERATED by tools/chunk2c.py - do not edit.", '#include "chunks.h"', "",
         "namespace assets {", "using mia::EntityType;", ""]
    for i, ch in enumerate(chunks):
        tiles = autotile(ch)
        flat = [t for row in tiles for t in row]
        c.append(f"// {ch.name}: tier {ch.tier}, {ch.width} wide, entry {ch.entry}, exit {ch.exit}")
        c.append(f"static const uint8_t c{i}_tiles[{len(flat)}] = {{")
        for r in range(ROWS):
            c.append("    " + ", ".join(str(t) for t in tiles[r]) + ",")
        c.append("};")
        if ch.ents:
            c.append(f"static const mia::ChunkEntity c{i}_ents[{len(ch.ents)}] = {{")
            for (e, col, row) in ch.ents:
                c.append(f"    {{{col}, {row}, EntityType::{ENTITY_CHARS[e]}}},")
            c.append("};")
        c.append("")
    c.append("const mia::Chunk kChunks[kChunkCount] = {")
    for i, ch in enumerate(chunks):
        ents = f"c{i}_ents" if ch.ents else "nullptr"
        c.append(f'    {{"{ch.name}", {ch.width}, {ch.tier}, {ch.entry}, {ch.exit}, '
                 f"c{i}_tiles, {ents}, {len(ch.ents)}}},")
    c.append("};")
    c.append("const uint64_t kChunkNext[kChunkCount] = {")
    for ch in chunks:
        c.append(f"    0x{allowed[ch.name]:016x}ull,   // {ch.name}")
    c.append("};")
    c += ["", "}  // namespace assets", ""]

    os.makedirs(OUT, exist_ok=True)
    for fname, lines in (("chunks.h", h), ("chunks.cpp", c)):
        path = os.path.join(OUT, fname)
        text = "\n".join(lines)
        if not os.path.exists(path) or open(path).read() != text:
            with open(path, "w") as f:
                f.write(text)
    tiers = {}
    for ch in chunks:
        tiers[ch.tier] = tiers.get(ch.tier, 0) + 1
    print(f"chunk2c: {len(chunks)} chunks (by tier {dict(sorted(tiers.items()))}), all fair")


if __name__ == "__main__":
    try:
        main()
    except ChunkError as e:
        print(f"chunk2c: ERROR: {e}", file=sys.stderr)
        sys.exit(1)
