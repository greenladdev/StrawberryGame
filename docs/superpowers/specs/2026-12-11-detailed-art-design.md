# Detailed art: full-resolution rendering with palette banks

Date: 2026-12-11
Branch: `detailed-art` (from `vines-and-insects`)

## Goal

Make the game's imagery much more detailed, in the direction of mockup C from
the brainstorming session: native 320×240 pixels instead of 160×120 doubled,
and far more colours on screen, while keeping gameplay exactly as it is.

## Decisions

| Question | Decision |
|---|---|
| Who makes the art | Claude draws a detailed first pass in code; the user or an artist can repaint any file later in Aseprite/LibreSprite/Piskel |
| Detail direction | Full 320×240 resolution with many more colours (mockup C) |
| First round of new art | Characters and objects; backgrounds and ground for all four settings |
| Deferred | HUD, menus and font (auto-converted 2× for now); extra animation frames |
| Colour model | 16 colours per image, each image tagged with one of up to 16 palette banks |
| Mia's dress | Slim A-line: shoulder width at the top, at most 14 px wide at the hem (of a 32 px frame) |

## Non-goals

- No change to physics, hitboxes, level chunks, the level generator or the
  fairness checker. All of them stay on the 160×120 logical grid.
- No new HUD, menu or font art in this round.
- No new animation frames. Every image keeps its current frame count.
- No change to the display, touch or audio drivers.

## 1. Rendering

### Resolution and coordinates

The renderer composes the frame at the panel's native 320×240. Game logic is
unchanged and keeps working in logical pixels (160×120). The scene converts
to panel pixels when drawing: `panel = logical × 2`.

The camera position is already 16.16 fixed point. The scene uses one extra
bit of it, so parallax layers, tiles and entities scroll in half-logical-pixel
(one panel pixel) steps, which makes scrolling smoother. Mia's screen x stays
fixed.

### Palette banks

- Every image is stored at 4 bits per pixel (16 colours) and carries a bank
  number, 0–15.
- Colour 0 is transparent in every bank.
- The index strip holds 8 bits per pixel: `bank × 16 + colour`.
- The renderer expands a finished strip through one 256-entry table of
  byte-swapped RGB565, built from the 16 banks × 16 colours of the current
  frame palette. Expansion no longer doubles pixels; it maps 320 indices to
  320 panel pixels per row.

### Strips and memory

- Strips keep their layout, measured in panel rows instead of logical rows:
  the HUD band is 32 rows and the playfield is 8 strips of 26 rows.
- Index strip: 320 × 32 bytes = 10 KB (today: 160 × 16 = 2.5 KB).
- The two panel buffers keep their current size (320 × 32 × 2 bytes each).
- The HUD dirty-skip behaviour stays: when the HUD hasn't changed, its strip
  is not redrawn or sent.

### Settings and fades

- Each bank has four 16-colour palettes, one per setting (garden, strawberry
  field, greenhouse, sunset).
- The frame palette is therefore 256 colours per setting.
- `PaletteFader` fades all 256 entries when the setting changes, as it fades
  16 today.
- Mia's bank has identical colours in all four settings.

### HUD, menus and font

These keep today's look. Bank 0's four palettes are today's four setting
palettes.

- **Images** (heart, pause icon, logo strawberry): converted at build time so
  each pixel becomes a 2×2 block, in bank 0.
- **Code-drawn UI** (the 3×5 font in `font.cpp`, buttons, panels, HUD bar):
  drawn with bank-0 colour indices at double scale. Font calls pass twice
  today's scale, and rectangles use doubled coordinates.

## 2. Art and pipeline

### Banks

Banks are assigned per image in `assets.json`. Their colours are listed per
setting in `palettes.json`.

| Bank | Used by |
|---|---|
| 0 | HUD, menus, font, heart, pause icon, logo strawberry (today's look, doubled) |
| 1 | Mia |
| 2 | Pickups: strawberry, golden, seed, sparkle |
| 3 | Ground hazards: slug, puddle, bramble, beetle |
| 4 | Flying hazards: bird, bee, dragonfly |
| 5 | Hanging vine |
| 6 | Sky gradient |
| 7 | Clouds |
| 8 | Far hills |
| 9 | Near hills (new layer) |
| 10 | Hedge and bushes |
| 11 | Ground tiles: grass, soil, platforms, pebbles |
| 12–15 | Spare |

### Image sizes

Every in-game image doubles in both directions:

| Image | Frame size | Frames |
|---|---|---|
| Mia | 32×48 | 15 (same animation table as today) |
| Strawberry, golden, seed, sparkle | 16×16 | 1, 1, 1, 3 |
| Slug, beetle, dragonfly | 32×16 | 2 each |
| Bird, bee | 32×24 | 2 each |
| Bramble, vine | 32×32 | 1, 2 |
| Puddle | 32×12 | 1 |
| Tiles | 32×32 | 10 (same tile ids) |

Hitboxes do not change. They are defined in logical pixels and keep their
current sizes and offsets relative to each sprite.

### Background layers

There are five horizontally repeating layers, drawn back to front. Each scrolls
at its own fraction of the camera speed.

| Layer | Size | Notes |
|---|---|---|
| Sky | Procedural, 208 rows | Bank 6 gradient with 4×4 ordered dithering, drawn per row (no image) to save frame time |
| Clouds | 320 × 64 | Shaded puffs, slowest scroll |
| Far hills | 320 × 80 | Rim light, dithered shade |
| Near hills | 320 × 64 | New layer |
| Hedge | 320 × 48 | Rounded bushes with highlights and leaf flecks |

The ground stays tile-based (bank 11), with grass blades along the top edge,
a soil gradient and pebbles.

### Mia

- Mia is drawn as one ASCII grid per frame in the art generator, so every
  pixel is deliberate and easy to touch up.
- She is 32×48, facing right, in the existing 15-frame layout:
  run 0–5, jump 6, fall 7, spin 8–11, slide 12–13, hurt 14.
- Her dress is a slim A-line: shoulder width at the top, at most 14 px wide
  at the hem.
- Her pigtail stays on the left side of the frame, outside the hurtbox.
- Palette (bank 1): transparent, 3 hair shades, 3 skin shades, 4 dress
  shades, shoes, eyes, eye highlight, blush, mouth, outline.

### Art generator (`tools/make_placeholder_art.py`)

- Rewritten to produce the detailed first pass.
- Backgrounds, clouds, bushes and ground are generated procedurally in the
  style of mockup C: shading ramps, ordered dithering, pebbles, grass blades.
- Characters, hazards and pickups are hand-authored grids.
- It writes indexed PNGs whose embedded palette is the bank's garden palette,
  so they open in a pixel editor with the right colours.
- `--only <names>` still regenerates selected files without touching
  hand-edited ones.

### Build conversion (`tools/png2c.py`)

- Packs each image at 4 bits per pixel and records its bank.
- Converts the bank-0 images (heart, pause icon, logo strawberry) 2× with nearest
  neighbour.
- Emits the 4 × 256-colour setting palettes from `palettes.json`.
- The build stops with a clear message when:
  - an image uses more than 16 palette indices
  - an image's size doesn't match its `assets.json` frame size and count
  - an image names a bank that `palettes.json` doesn't define
  - a bank is missing any of the four settings, or has a setting without
    exactly 16 colours

## 3. Performance

- SPI cost does not change: the game already sends a full 320×240 RGB565
  frame.
- The added cost is composition on the CPU: about 4× the pixels, and five
  background layers instead of two.
- The estimate is a few milliseconds of composition per frame, overlapping
  with the roughly 15 ms DMA transfer at 80 MHz.

**Budget:** the worst frame stays under 28 ms on the ST7789 board, measured
with `-DCYD_FPS_OVERLAY=1`.

**If it's over budget,** apply these in order until it fits:

1. Fill the sky per row instead of sampling an image (done from the start).
2. Skip sky rows that an opaque layer fully covers.
3. Store and draw clouds at half horizontal resolution.
4. Merge the near hills into the far hills layer.

## 4. Testing

- **Unchanged tests:** every existing native test (physics, level, fairness,
  input, audio, persistence, game) passes without changes. This shows that
  gameplay didn't move.
- **New renderer tests:**
  - bank composition (`bank × 16 + colour`)
  - colour 0 is transparent in every bank
  - the 256-entry expansion
  - the 256-colour fade
  - sprites at doubled coordinates, including half-step scroll
  - clipping at strip edges
  - the HUD strip is still skipped when nothing changed
- **Build-check tests:** `png2c.py` rejects each error case listed above.
- **Screens:** `test_scene` also saves a screenshot of each of the four
  settings and a lineup of every hazard and pickup to `.pio/screens/`, for
  review without the board.
- **Board:** the user flashes the board and reads the FPS overlay after build
  steps 1 and 5.

## 5. Build order

The game builds and runs at the end of every step.

1. **New renderer, old art.** Native-resolution strips, 8-bit index strip,
   palette banks and a 256-entry expansion. Today's art is converted 2× into
   bank 0, so the game looks identical. Measure on the board.
2. **Palette pipeline.** The `palettes.json` bank format, `assets.json` bank
   fields, `png2c.py` packing and build checks.
3. **Backgrounds and ground.** The five parallax layers and new tiles for all
   four settings.
4. **Characters and objects.** Mia, every hazard and every pickup at the new
   sizes.
5. **Finish.** New screenshots, a final board speed check, and updated
   `assets_src/README.md` and `README.md`.

## Risks

- **Composition time on the board** is estimated, not measured. Step 1
  measures it before any art is drawn, and the fallbacks above are ordered
  by visual cost.
- **Flash size:** the new art is about 4× today's image bytes plus larger
  backgrounds. That is well under 1 MB of the roughly 3.5 MB free, but step 3
  checks the firmware size.
- **Art quality:** the first pass is generated by Claude. The pipeline is
  designed so any file can be repainted by hand later without code changes.
