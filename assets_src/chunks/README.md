# Level chunks

The endless level is stitched together from short hand-made **chunks**. Each
`.txt` file here can hold several. They're converted (and checked for
fairness) automatically when you build.

## Format

```
; comment lines start with ';'
@chunk my_chunk_name tier=2
..............
..............
......S.......
..............
......^.......
##############
##############
```

- `@chunk <name> tier=<0-5>`, followed by exactly **7 rows**, all the same width
  (**8–24 columns**). One tile = 16×16 pixels; the screen is 10 tiles wide.
- **Tier**: 1 is easiest, 5 is hardest. Tier 2 unlocks at 500 m, 3 at 1000 m,
  4 at 1500 m and 5 at 2000 m. Lower tiers stay in the mix. There must be
  exactly one `tier=0` chunk: the safe start (no hazards).

| Char | Meaning |
|---|---|
| `.` | Empty (sky) |
| `#` | Ground, solid (grass and edges are added automatically) |
| `=` | Platform, one-way: Mia jumps up through it and lands on top |
| `*` | Seed (10 points) |
| `S` | Strawberry (50) |
| `G` | Golden strawberry (250) |
| `s` | Slug (put it directly above the ground) |
| `^` | Bramble (directly above the ground) |
| `~` | Puddle (directly above the ground) |
| `b` | Bird. Put it **two rows above** the ground surface (row 4 on standard 2-deep ground) so it's at head height: jump over or slide under |
| `v` | Hanging vine. Put it **directly above the ground** (row 5 on standard ground). It hangs from the sky, so it can't be jumped: Mia must slide under it |
| `e` | Beetle. Put it **directly above the ground**. When it reaches the edge of the screen it crawls left towards Mia, up to 4 tiles, so it needs ground under it for the 4 columns to its left. Jump over it |
| `z` | Bee. Put it **directly above the ground**, with 2 empty rows above it. It hovers in place and bobs between ground level (jump it) and above Mia's head (run under it) |
| `d` | Dragonfly. Put it **two rows above** the ground, like a bird. It flies left towards Mia, up to 5 tiles, so the 5 cells to its left must be empty. Jump over or slide under |

## Rules (checked at build time)

- Start and end with **2 flat ground columns** with no hazards (a runway).
- Standard ground is 2 rows deep (rows 6–7). Up to 4 deep is fine. The entry
  and exit heights are read from the first and last column.
- Don't put platforms higher than row 3, or Mia jumps up under the score bar.
- At most 8 hazards per 16 columns.
- Moving insects must stay inside their own chunk: a beetle needs to be at
  column 7 or later and a dragonfly at column 8 or later (counting from 1).
  They start moving when they reach the right edge of the screen, and the
  fairness check replays that motion exactly.
- **Fairness**: `tools/fairness.py` simulates Mia with the game's exact physics
  and searches every way to play the chunk. It must be crossable without
  being hit:
  - at the slowest speed the chunk's tier can appear at (gaps are hardest slow),
  - at the top speed (hazard spacing is hardest fast),
  - with inputs that only change every 2 ticks (no frame-perfect tricks).

  If not, the build fails and says which chunk and column:

  ```
  chunk2c: ERROR: unfair chunks:
    assets_src/chunks/50_tier5.txt:20 chunk 'bird_gap': no safe route past column 14 at 2.83 px/tick
  ```

Run `python3 tools/fairness.py` to check every chunk without building.
