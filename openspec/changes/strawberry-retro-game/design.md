## Context

This is a new firmware project with no existing code. The target is the AITRIP ESP32-2432S028R ("Cheap Yellow Display", CYD):

| Peripheral | Part | Pins / notes |
|---|---|---|
| MCU | ESP32-WROOM-32 (dual core, 240MHz) | ~320KB usable RAM, **no PSRAM**, 4MB flash |
| Display | 2.8" 240×320 ILI9341 (some revisions: ST7789) | HSPI: SCK 14, MOSI 13, MISO 12, CS 15, DC 2, backlight 21 |
| Touch | XPT2046 resistive, **single point** | Separate bus: CLK 25, MOSI 32, MISO 39, CS 33, IRQ 36 |
| Audio | SC8002B amp → speaker header | GPIO 26 (DAC2) |
| RGB LED | Common anode (active low) | R 4, G 16, B 17 |
| BOOT button | GPIO 0 | Readable at runtime; used only for maintenance (calibration) |

The game is an auto-scrolling side runner starring Mia (brown hair, pigtail, no hat). Input is touch only. The two hard constraints are **SPI bandwidth** (a full 320×240 RGB565 frame is 1.23 Mbit, about 31ms at 40MHz) and **RAM** (a full frame buffer would take 150KB of the ~320KB).

## Goals / Non-Goals

**Goals:**
- Steady 30 FPS with smooth parallax scrolling and no visible tearing or flicker.
- Jump fires within one frame (≤ 33ms) of touch-down, so the game feels responsive.
- Game logic can be built and unit-tested on a desktop PC without the board.
- Art, tile chunks and sounds live as editable source files that a build step converts into flash-resident C arrays.
- One firmware build that works on both the ILI9341 and ST7789 board variants, detecting the panel at boot.

**Non-Goals:**
- Background music during gameplay. Sound effects and a short title jingle only; music can come in a later change.
- Use of the SD card, light sensor or Wi-Fi/Bluetooth (no online leaderboards).
- Multi-touch or physical game buttons.
- Hand-designed finite levels. The world is endless and built from chunks.
- Portrait orientation.

## Decisions

### 1. PlatformIO + Arduino framework + LovyanGFX
- **Choice**: PlatformIO with the `espressif32` platform pinned to a fixed version (Arduino-ESP32 2.0.x / IDF 4.4), and LovyanGFX for both the display and the XPT2046 touch.
- **Why**: LovyanGFX supports DMA pushes, has a clean C++ config class for custom pin maps, handles ILI9341 and ST7789 with the same API, and can drive the touch controller on its own SPI pins. Pinning the platform keeps the legacy I2S built-in-DAC audio path available (see decision 7).
- **Alternatives**: TFT_eSPI, which is configured through a global `User_Setup.h` that's awkward to switch per build target and has a weaker separate-touch-bus story. Raw ESP-IDF is more control but much more boilerplate for little gain.

### 2. Chunky 160×120 logical resolution, drawn at 2×
- **Choice**: All game art and coordinates use a **160×120 logical pixel grid**. Each logical pixel becomes a 2×2 block on the 320×240 panel. Tiles are 16×16 logical (32×32 on screen); the playfield is 10 tiles wide.
- **Why**: It gives an authentic retro look with no mixed pixel sizes. It quarters the compositing work, and art is quick to draw. Scrolling moves one logical pixel at a time, which is how 8/16-bit consoles behaved.
- **Alternatives**: Native 320×240 art, which costs 4× the drawing work and asset space and looks less retro. Fractional scaling, which looks blurry or uneven.

### 3. Indexed colour and palettes
- **Choice**: All assets are **4-bit indexed** (16 colours) against a palette. Each palette is a 16-entry RGB565 lookup table. Each setting (garden, strawberry field, greenhouse, sunset) has its own palette, and we fade between them by blending the tables.
- **Why**: 4bpp halves asset size compared with 8bpp. Palette swaps give "new world" variety at almost no cost. Fading the table enables smooth setting changes and hit flashes (a white palette for invulnerability blinks).
- **Alternatives**: Assets stored directly as RGB565, which are 4× larger, can't be palette-swapped, and make fades expensive.

### 4. Strip rendering with double-buffered DMA
- **Choice**: The renderer composes each frame top to bottom in **horizontal strips**. Each strip is 20 logical rows (40 panel rows). For each strip:
  1. Compose a 160×20 **8-bit index line buffer** (3.2KB) from the layers, back to front: sky colour bands → far parallax (hills, scrolling at ¼ speed) → mid parallax (hedges, ½ speed) → tilemap (1×) → entities and Mia → HUD.
  2. Expand it through the palette into a 320×40 RGB565 buffer (25.6KB), doubling each pixel horizontally and vertically.
  3. Start a DMA push of that buffer to the panel. Composing the next strip into the **second** RGB565 buffer happens while the DMA runs.
- **Budget**: about 55KB of RAM in total for two output buffers plus the index buffer. There are 6 strips per frame.
- **SPI clock**: Run the display at 55–80MHz where the panel tolerates it; many CYD ILI9341 boards run happily at 55MHz or more. At 40MHz a full frame takes about 31ms, which only just fits the 33ms budget.
- **Dirty-band optimisation**: The 16-logical-row HUD band at the top is redrawn only when the score or lives change. That cuts about 13% of the transfer, which matters at 40MHz.
- **Tearing**: The ILI9341 has no usable tearing-effect (TE) pin on the CYD, so some tearing is possible. Mitigations are drawing top to bottom in the same direction as the panel refresh, and keeping per-frame scroll steps small (1–3 logical pixels).
- **Alternatives considered**:
  - Full frame buffer: no PSRAM, so a full 150KB buffer is too much.
  - 8-bit full frame buffer (77KB), expanded during the push: possible, but it still needs a streaming expansion stage, so we'd gain little over strips.
  - The ILI9341's built-in hardware scroll: it moves the whole screen as one layer (no parallax, and the HUD scrolls too). Rejected.
  - Drawing only what changed (dirty rectangles): it doesn't help a side-scroller, where everything moves every frame.

### 5. Fixed-timestep game loop at 30Hz with fixed-point physics
- **Choice**: The main loop on core 1 runs at a fixed 30Hz tick: read input events → update the game → render. Positions and velocities use **16.16 fixed-point** integers in logical pixels, not floating point. If a frame overruns, logic catches up by at most 2 ticks before frames are dropped, so the game never runs in slow motion for long.
- **Why**: A fixed step makes jump arcs deterministic, which matters for fairness (decision 8) and for desktop unit tests. Fixed-point math is predictable and fast.
- **Alternatives**: Variable timestep (a frame-rate-dependent jump arc complicates fairness guarantees). Floating point (works on the ESP32 FPU, but fixed-point keeps the desktop and device builds bit-identical).

### 6. Touch input: sampling task, gesture recogniser, zones
- **Choice**: A FreeRTOS task on core 0 polls the XPT2046 at **~120Hz** (the IRQ pin on GPIO 36 gates reads, so reads are skipped when nothing is touching). Raw samples go through a median-of-3 filter plus a pressure threshold, then into a gesture recogniser. The recogniser posts events to a lock-free queue that the game reads at each tick.
- **Control mapping** (during play):
  - **Touch-down anywhere outside the slide zone → jump**, fired on touch-down rather than release so it feels instant. Holding keeps the jump rising (variable height, up to a cap); releasing early cuts upward velocity. A second touch-down in mid-air → double jump (once per airtime).
  - **Slide zone (the bottom-left quarter of the screen) → slide** while held.
- **Change from proposal**: "swipe down to slide" is **dropped**. Recognising a swipe means waiting to see if a touch-down is a swipe or a tap, which would delay every jump. The dedicated slide zone keeps both actions instant. The proposal is updated to match.
- **Calibration**: Built-in default raw-to-screen constants for the CYD. A 4-corner calibration screen runs on first boot, or when the BOOT button is held at power-up. Results are saved in NVS.
- **Alternatives**: Polling only once per game tick (30Hz), which adds up to 33ms of jitter and misses short taps. Interrupt-driven reads, where the XPT2046's IRQ pin is noisy and still needs SPI reads.

### 7. Audio: small software synth on the built-in DAC
- **Choice**: An audio task on core 0 runs a small synth with **2 square-wave channels (variable duty) + 1 noise channel** at 16kHz, 8-bit. It writes through the legacy I2S built-in-DAC mode to GPIO 26 via DMA. Sound effects are short note-sequence tables (frequency, duration, volume, channel). The game triggers them with `sfx_play(id)`, which posts to a queue. A mute setting is saved in NVS.
- **Why**: Two to three voices let sounds overlap (a pickup during a jump) and give a recognisably chiptune feel for very little CPU (<3% of one core).
- **Fallback**: If the I2S-DAC path misbehaves on the pinned core version, a single-voice LEDC square wave on GPIO 26 is used behind the same `sfx_play` interface.
- **Alternatives**: LEDC `tone()` only (one voice, no mixing). Recorded WAV clips (flash-hungry, and they don't match the retro style).

### 8. Level generation: streamed chunks with physics-derived fairness
- **Choice**: Level chunks are authored as **ASCII tile maps** (e.g. `#` ground, `=` platform, `S` strawberry, `G` golden, `s` slug, `b` bird, `^` bramble, `~` puddle, `v` hanging vine). Each is 8–24 columns wide and 7 rows tall, with a metadata header giving difficulty tier, entry ground height and exit ground height. A build script converts them into C arrays.
- **Runtime**: A ring buffer of **24 tile columns** (about 2.4 screens) is filled ahead of the camera. When there's room, the generator picks the next chunk from a seeded xorshift PRNG. It chooses among chunks whose difficulty tier is ≤ the current tier and whose entry height is compatible with the previous chunk's exit height. Entities in a chunk are stored with their columns and spawned into a fixed pool of 16 when the column comes within ~1 screen of the camera. This keeps hazards on screen well under 16 even in dense chunk runs.
- **Fairness**: `tools/fairness.py` copies the C++ physics step exactly, then searches every input sequence over each chunk. Inputs may change only every 2 ticks, so no route can need frame-perfect timing. Each chunk is checked at the slowest speed its tier can appear at (gaps are hardest when slow), at the midpoint and at max speed (hazard spacing is hardest when fast), each from two sub-tile starting offsets. Joins between chunks with different ground heights are checked separately, and pairs that fail are left out of the neighbour table. A chunk that fails is rejected at build time. A C++ unit-test bot also plays 20 generated runs of 5000 m with the real `Player::step` and must never be hit.
- **Difficulty**: Scroll speed goes up linearly from 1.5 to 3.5 logical px/tick over the first ~3000 m of distance. The chunk tier goes up every 500 m. The setting (palette and backgrounds) changes every 1000 m with a 1-second palette fade.
- **Alternatives**: Fully random tile-by-tile generation, which is hard to make fair and looks chaotic. Fixed level sequences (not endless, more authoring).

### 9. Collision: forgiving bounding boxes
- **Choice**: Collisions use axis-aligned bounding boxes in logical pixels. Mia's hurtbox is **smaller than her sprite** (8 of 16 px wide, without the pigtail). Pickup boxes are **larger** than their sprites. Platforms are one-way. Mia's screen x is fixed, so she can't be "stopped" by a wall. Running into the face of a ground step costs a life, and she respawns floating above the level (the same as after a pit) until there's ground below. The fairness checker treats walls as failures, so authored chunks never force one.
- **Why**: Generous collision is standard in good runners and makes deaths feel fair at low resolution.

### 10. Code layout separating hardware from game logic
```
src/
  main.cpp            // setup, task start, fixed-step loop
  hal/                // board-specific: display, touch, audio, led, storage
  gfx/                // renderer, palette, tilemap & sprite blit, font
  game/               // pure C++: state machine, player, entities, level, score
  assets/             // GENERATED .h files (do not edit)
assets_src/           // PNG sprites/tiles, ASCII chunks, sfx tables
tools/                // png2c.py, chunk2c.py, fairness checker
test/                 // Unity tests run in the `native` env
```
- `game/` has **no hardware dependencies**. It reads an `InputEvents` struct and writes to an abstract render/audio interface. PlatformIO envs: `cyd` (device, auto-detects panel) and `native` (tests).
- Assets are regenerated by a PlatformIO pre-build script, so generated headers never drift from their sources.

### 11. Persistence
- **Choice**: Arduino `Preferences` (NVS), namespace `mia`. Keys: `hi` (uint32 high score), `mute` (bool), `cal` (touch calibration blob), `ver` (schema version). The high score is written **only at game over and only if beaten**, to limit flash wear.

### 12. Mia's sprite and animation
- Mia's sprite is **16×24 logical pixels** (32×48 on screen), with brown hair and a pigtail, no hat. It uses a shared character-palette range so setting palettes don't recolour her (indices 12–15 are reserved for Mia and stay constant).
- Animations: run (6 frames, with the pigtail bouncing out of phase with her stride), jump-up (pigtail trailing downward), fall (pigtail flipped up), double-jump (spin, 4 frames), slide (2 frames), hurt (1 frame + blink).

### 12b. Sound-effect data
- Sound effects are small C++ note tables (`src/audio/sfx_data.cpp`), not a converted asset format. Each one is a handful of numbers, so a converter wouldn't pay for itself. `assets_src/sfx/README.md` documents the format.

### 13. Panel auto-detection at boot
- **Choice**: Before the graphics library starts, briefly drive the display SPI bus by hand (MISO on GPIO 12 is wired) and read the panel ID. The ILI9341 replies to `RDID4` (0xD3) with `0x9341`; the ST7789 replies to `RDDID` (0x04) with `0x85 0x85 0x52`. The matching LovyanGFX panel class is then created, with that variant's inversion and colour-order settings. If neither ID reads cleanly, default to ST7789 (the primary development board, see Open Questions). A `CYD_PANEL` build flag can force a choice.
- **Why**: Both variants are sold as "ESP32-2432S028R" and look almost the same, so asking users to choose a build is error-prone. One binary works everywhere.
- **Alternatives**: Separate build targets per variant (easy to flash the wrong one, giving mirrored, inverted or blank screens). LovyanGFX's generic autodetect (built for known dev boards, not the CYD's pin-out).

## Risks / Trade-offs

- [The display can't hold 30 FPS at a safe SPI clock] → Try 55/60/80MHz per board at startup with a built-in test pattern, and fall back to the HUD dirty-band trick. As a last resort, lock to 25 FPS with logic at a fixed 25Hz, tuned so gameplay feels the same.
- [Visible tearing during fast scrolling, with no TE pin] → Keep scroll steps small, draw top to bottom, and test on hardware early (the first tasks build a scrolling test scene before any gameplay).
- [ST7789 vs ILI9341 boards differ in colour order and inversion] → Panel auto-detection at boot (decision 13) applies the right driver, `invert` and `rgb_order`. A `-DCYD_PANEL=ILI9341|ST7789` build flag can override it, and a colour test pattern can be checked if colours look wrong.
- [Resistive touch noise or false touches] → Pressure threshold, median filter, and a minimum interval between touch-downs (~60ms). Calibration can be run again via the BOOT button.
- [The I2S built-in-DAC mode is deprecated in newer cores] → Pin the platform version. The `sfx_play` interface hides the backend, and the LEDC fallback is ready.
- [Players instinctively try to swipe] → The title screen shows a short "Tap = jump · Hold bottom-left = slide" hint with icons. The slide zone is drawn faintly during the first run.
- [Real-time limits are hard to check by inspection] → An on-screen FPS / frame-time overlay can be switched on with a build flag. Logic is tested on the desktop; frame timing is tested on hardware.
- [The pigtail makes a hurtbox feel unfair] → It's excluded from the hurtbox (decision 9).

## Migration Plan

Not applicable. This is a new project. To deploy: `pio run -e cyd -t upload`. To roll back, reflash a previous build.

## Open Questions

- ~~Which display variant is your board?~~ **Resolved**: the development board is the USB-C + micro-USB ("2USB") version, so it's expected to be **ST7789**. Hardware bring-up and tuning (SPI clock, colour inversion and order, tearing checks) will be done on the ST7789 first. ILI9341 support stays in through auto-detection but is secondary and needs testing on an ILI9341 board.
- **Is a speaker connected?** The CYD has a speaker header but often ships without a speaker. Audio can be checked with any small 8Ω speaker.
- **Art authoring**: Who draws Mia and the tiles? The tasks can produce placeholder pixel art in code-generated PNGs that you can replace later in any pixel editor (Aseprite, Piskel, LibreSprite).
- **Title jingle / music**: Is a short title jingle enough for now, with in-game music left to a later change?
