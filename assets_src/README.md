# Game art and data sources

Everything in this folder is converted into C++ automatically when you build
(`tools/pio_assets.py` runs before each build if anything here has changed).
The generated files in `src/assets/` should never be edited by hand.

## Palettes (`palettes.json`)

All art uses **16 colours**. The index of a colour means the same thing in every
image, and each *setting* (garden, strawberry field, greenhouse, sunset)
supplies its own colours for indices 0–11. Indices 12–15 always come from
`mia` and never change, so Mia looks the same everywhere.

| Index | Meaning | Garden colour |
|---|---|---|
| 0 | Sky. **Transparent** in sprites, tiles and parallax layers | `#7ec8ff` |
| 1 | Sky horizon / water | `#c8ecff` |
| 2 | Far hills | `#9bd3a0` |
| 3 | Far hills shade | `#6fb38a` |
| 4 | Dark green | `#1e6b3a` |
| 5 | Leaf green | `#3fa34d` |
| 6 | Soil | `#8b5a2b` |
| 7 | Soil dark | `#5a3820` |
| 8 | Strawberry red | `#e8283c` |
| 9 | Dark red | `#9e1530` |
| 10 | Gold (golden strawberry) | `#ffd23c` |
| 11 | White | `#fff8f0` |
| 12 | Mia's hair (brown) | `#7a4a26` |
| 13 | Mia's skin | `#ffd2b0` |
| 14 | Mia's dress | `#ff7fae` |
| 15 | Outline | `#1a1020` |

The style follows a PICO-8-like approach: few colours, a dark outline (15)
around characters and objects, and a lighter highlight colour on top.

## Image rules

- **Indexed PNG** (palette mode) using only indices 0–15. RGB images are rejected.
- **Frames side by side**, left to right, all the same size. Frame sizes are
  listed in `assets.json`.
- Frame width must be **even** (two pixels are packed into each byte).
- The game shows each pixel as a 2×2 block on the screen.

| File | Frame size | Frames |
|---|---|---|
| `sprites/mia.png` | 16×24 | 15 (see below) |
| `sprites/strawberry.png`, `golden.png`, `seed.png` | 8×8 | 1 |
| `sprites/sparkle.png` | 8×8 | 3 |
| `sprites/slug.png` | 16×8 | 2 |
| `sprites/bird.png` | 16×12 | 2 |
| `sprites/vine.png` | 16×16 | 2 (stem segment, tip) |
| `sprites/bramble.png` | 16×16 | 1 |
| `sprites/beetle.png` | 16×8 | 2 (walk cycle), facing left |
| `sprites/bee.png` | 16×12 | 2 (wings), facing left |
| `sprites/dragonfly.png` | 16×8 | 2 (wings), facing left |
| `sprites/puddle.png` | 16×6 | 1 |
| `sprites/heart.png`, `pause.png` | 8×8 | 1 |
| `sprites/logo_berry.png` | 16×16 | 1 |
| `tiles/tiles.png` | 16×16 | 10 (frame N = tile id N; frame 0 empty) |
| `tiles/far_hills.png` | 160×40 | 1, repeats horizontally |
| `tiles/mid_hedge.png` | 160×24 | 1, repeats horizontally |

### Mia's frames (`mia.png`, facing right)

| Frames | Animation |
|---|---|
| 0–5 | Run. The pigtail bounces out of step with her legs |
| 6 | Jump (going up). Pigtail hangs down behind |
| 7 | Fall. Pigtail flips up |
| 8–11 | Double-jump spin |
| 12–13 | Slide (frame 13 has a dust puff) |
| 14 | Hurt |

Mia's hurtbox ignores the pigtail (the left 4 columns), so keep the pigtail on
the left side of the frame.

### Tile ids (`tiles.png`)

| Id | Tile |
|---|---|
| 0 | Empty |
| 1 | Grass top |
| 2 | Soil |
| 3 | Platform |
| 4 / 5 | Grass top, left / right edge |
| 6 / 7 | Platform, left / right end |
| 8 / 9 | Soil, left / right edge |

## Replacing the placeholder art

The current art was made by `tools/make_placeholder_art.py` from ASCII drawings.
To draw your own:

1. Open the PNG in **Aseprite**, **LibreSprite** or **Piskel** (all free, or
   cheap). Make sure the sprite is in *Indexed* colour mode. The PNGs already
   contain the garden palette in the right order.
2. Edit pixels using only the existing palette entries. Don't reorder or add
   colours.
3. Keep the canvas size: frame width × number of frames, by frame height.
4. Save as PNG and rebuild (`pio run -e cyd -t upload`). The build converts it
   automatically and stops with a clear message if a rule is broken.

Once you've hand-edited a file, don't run `make_placeholder_art.py` again
without `--only <other names>`, or it will overwrite your work.

To add or resize frames, update `assets.json` (and the frame list above and the
animation table in `src/game/anim.h`).

## Level chunks (`chunks/`) and sounds (`sfx/`)

See `chunks/README.md` and `sfx/README.md`.
