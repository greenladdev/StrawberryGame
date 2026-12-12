# Game art and data sources

Everything in this folder is converted into C++ automatically when you build
(`tools/pio_assets.py` runs before each build if anything here has changed).
The generated files in `src/assets/` should never be edited by hand.

## Palettes and banks (`palettes.json`)

Art is drawn at the screen's own resolution, **320×240**. Each image uses at
most **16 colours** (indices 0–15) and names a **palette bank** in
`assets.json`. On screen a pixel becomes colour `bank × 16 + index`, so
different images can use different sets of 16 colours. **Index 0 is
transparent** in every image.

Banks with `settings` get their own colours in each setting (garden,
strawberry field, greenhouse, sunset) and fade between them. Banks with `all`
look the same everywhere, so Mia and the objects never change colour.

| Bank | Name | Used by | Colours |
|---|---|---|---|
| 0 | base | plain fills: slide-hint dots, backgrounds (`settings`) | 0 sky, 1 horizon, 2–3 hills, 4–5 greens, 6–7 soil, 8–9 reds, 10 gold, 11 white, 12 brown, 13 skin, 14 pink, 15 outline |
| 1 | mia | Mia (`all`) | 1–3 hair light/mid/dark, 4–6 skin light/mid/shade, 7–10 dress light/mid/dark/deep, 11 shoes, 12 eyes, 13 eye highlight, 14 blush, 15 outline |
| 2 | pickups | strawberry, golden, seed, sparkle (`all`) | 1–5 berry light → deep, 6 seed fleck, 7–9 leaf dark/mid/light, 10–12 gold light/mid/dark, 13 white, 14 seed pickup (cream), 15 outline |
| 3 | ground_hazards | slug, puddle, bramble, beetle (`all`) | 1–3 slug body light/mid/dark, 4–5 shell light/dark, 6–8 water light/mid/dark, 9–10 bramble stem/dark, 11 thorn tip, 12–13 beetle red/dark, 14 highlight, 15 outline |
| 4 | flying_hazards | bird, bee, dragonfly (`all`) | 1–3 bird light/mid/dark, 4 beak, 5–6 bee yellow/dark, 7 stripe, 8 wing white, 9 wing tint, 10–12 dragonfly light/mid/dark, 13 eye white, 14 eye red, 15 outline |
| 5 | vine | vine (`all`) | 1–6 green dark → light, 15 outline |
| 6 | sky | drawn by the game, no image (`settings`) | 1–8 top → horizon (dithered gradient) |
| 7 | clouds | `clouds.png` (`settings`) | 1–4 light → shadow |
| 8 | far_hills | `far_hills.png` (`settings`) | 1 rim, 2 light, 3 mid, 4 shade |
| 9 | near_hills | `near_hills.png` (`settings`) | 1 rim, 2 light, 3 mid, 4 shade |
| 10 | hedge | `hedge.png` (`settings`) | 1–5 dark → light |
| 11 | tiles | `tiles.png` (`settings`) | 1–4 grass dark → light, 5–9 soil light → dark, 10–12 pebble light → dark, 13–15 platform wood light → dark |
| 12 | ui | cards, buttons, pills, icons, top bar, calibration targets (`all`) | 1–3 paper light/mid/shade, 4 paper edge, 5–7 red light/mid/dark, 8 gloss highlight, 9–11 wood light/mid/dark, 12–13 leaf dark/light, 14 gold, 15 outline |
| 13 | font | both fonts (`all`) | 1–3 white fill light → dark, 4–6 gold fill, 7–9 red fill, 15 outline |
| 14 | logo | logo, logo berry, logo sparkle (`all`) | 1–4 berry red light → deep, 5–7 leaf dark/mid/light, 8–10 cream letters light → dark, 11–12 gold, 13 white, 14 pink, 15 outline |
| 15 | | spare | |

The build stops with a clear message if an image uses an index above 15, names
a bank that isn't defined, or a bank is missing colours for a setting.

## Image rules

- **Indexed PNG** (palette mode) using only indices 0–15. RGB images are rejected.
- **Frames side by side**, left to right, all the same size. Frame sizes,
  frame counts and banks are listed in `assets.json`; the build stops if a
  sheet has a different number of frames, or if Mia or the tiles don't match
  their gameplay sizes.
- Frame width must be **even** (two pixels are packed into each byte).
- One image pixel is one screen pixel. (`assets.json` also accepts
  `"scale": 2` to double a half-resolution image at build time; no image uses
  it now.)

| File | Frame size | Frames | Bank |
|---|---|---|---|
| `sprites/mia.png` | 32×48 | 15 (see below) | 1 |
| `sprites/strawberry.png`, `golden.png`, `seed.png` | 16×16 | 1 | 2 |
| `sprites/sparkle.png` | 16×16 | 3 | 2 |
| `sprites/slug.png` | 32×16 | 2 | 3 |
| `sprites/puddle.png` | 32×12 | 1 | 3 |
| `sprites/bramble.png` | 32×32 | 1 | 3 |
| `sprites/beetle.png` | 32×16 | 2 (walk cycle), facing left | 3 |
| `sprites/bird.png` | 32×24 | 2 (wings), facing left | 4 |
| `sprites/bee.png` | 32×24 | 2 (wings), facing left | 4 |
| `sprites/dragonfly.png` | 32×16 | 2 (wings), facing left | 4 |
| `sprites/vine.png` | 32×32 | 2 (stem segment, tip); the segment's top and bottom rows match | 5 |
| `ui/font_regular.png` | 10×12 | 48 (see Fonts) | 13 |
| `ui/font_heading.png` | 16×20 | 48 (see Fonts) | 13 |
| `ui/card.png` | 8×8 | 9 (see UI kit) | 12 |
| `ui/card_vine.png` | 16×16 | 2 (top-left, bottom-right corner) | 12 |
| `ui/button.png` | 8×30 | 6 (see UI kit) | 12 |
| `ui/pill.png` | 8×22 | 6 (see UI kit) | 12 |
| `ui/icons.png` | 16×16 | 9 (see UI kit) | 12 |
| `ui/hud_bar.png` | 320×32 | 1, the whole top bar | 12 |
| `ui/cal_target.png` | 32×32 | 2 (pending, done) | 12 |
| `ui/logo.png` | 216×64 | 1 | 14 |
| `ui/logo_berry.png` | 16×16 | 1, bobs beside the logo | 14 |
| `ui/logo_sparkle.png` | 16×16 | 4 (twinkle: small, large, medium, tiny) | 14 |
| `tiles/tiles.png` | 32×32 | 10 (frame N = tile id N; frame 0 empty) | 11 |
| `tiles/clouds.png` | 320×64 | 1, repeats horizontally | 7 |
| `tiles/far_hills.png` | 320×80 | 1, repeats horizontally | 8 |
| `tiles/near_hills.png` | 320×64 | 1, repeats horizontally | 9 |
| `tiles/hedge.png` | 320×48 | 1, repeats horizontally | 10 |

### Mia's frames (`mia.png`, facing right)

| Frames | Animation |
|---|---|
| 0–5 | Run. The pigtail bounces out of step with her legs |
| 6 | Jump (going up). Pigtail hangs down behind |
| 7 | Fall. Pigtail flips up |
| 8–11 | Double-jump spin |
| 12–13 | Slide (frame 13 has a dust puff) |
| 14 | Hurt |

Mia's hurtbox ignores the pigtail (the left 8 columns), so keep the pigtail on
the left side of the frame. Her shoes sit on row 46 with their outline on row 47,
which touches the grass. Slide frames fit in the bottom 24 rows.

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

### Fonts (`font_regular.png`, `font_heading.png`)

- One glyph per cell, in the order of the `"chars"` string in `assets.json`
  (`ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789'!-=.,:/?%()`). Lower case is drawn as
  upper case; space isn't in the sheet.
- Each glyph starts at the cell's left edge. The build measures each glyph's
  width from its pixels (rightmost used column), so there must be no padding
  on the left. Digits all advance by the width of `0`, so draw no digit wider
  than `0`.
- Use only colours 1–3 (the fill: 1 at the top, 3 at the bottom) and 15 (the
  outline). The game makes gold and red text by shifting 1–3 to 4–6 or 7–9.
- The build stops if the number of glyphs doesn't match `"chars"`.

### UI kit

| Sheet | Frame order |
|---|---|
| `card` | top-left, top, top-right, left, fill, right, bottom-left, bottom, bottom-right. The edges and fill repeat to make any size, so they must tile without seams; only the rounded outer corners (radius ≤ 3 px) may be transparent |
| `button`, `pill` | left cap, middle, right cap (normal), then the same three pressed. The middle repeats horizontally |
| `icons` | heart, empty heart, strawberry, flag, trophy, pause, speaker, speaker muted, down arrow |
| `cal_target` | pending, done |

`logo.png` leaves two 16×16 spots empty, at (15, 11) and (185, 11), where the
game draws the bobbing `logo_berry`.

## Repainting the art

The current art is a detailed first pass drawn in code: the bank-0 UI images by
`tools/make_placeholder_art.py`, everything else by the generators in
`tools/art/`. To repaint a file:

1. Open the PNG in **Aseprite** (or LibreSprite / Piskel) in *Indexed* colour
   mode. The PNG already contains its bank's garden colours in the right order.
2. Use only indices 0–15; don't reorder or add colours. To change a colour
   itself, edit the bank in `palettes.json`.
3. Keep the canvas size: frame width × number of frames, by frame height.
4. Save as PNG and rebuild (`pio run -e cyd -t upload`). The build converts it
   automatically and stops with a clear message if a rule is broken.

To regenerate some of the drawn art, run
`python3 tools/make_placeholder_art.py --only <names>`. Once you've hand-edited
a file, leave its name out of `--only`, or it will overwrite your work.

To add or resize frames, update `assets.json` (and the frame list above and the
animation table in `src/game/anim.h`).

## Level chunks (`chunks/`) and sounds (`sfx/`)

See `chunks/README.md` and `sfx/README.md`.
