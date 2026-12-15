# Mia's Strawberry Adventure

A retro side-scrolling runner for the **AITRIP ESP32-2432S028R** ("Cheap Yellow
Display"). Mia, a girl with brown hair in a pigtail, runs through gardens,
strawberry fields, greenhouses and sunsets collecting strawberries while
dodging slugs, birds, brambles, puddles, hanging vines, beetles, bees,
dragonflies and gaps.

- Detailed 320×240 pixel art with five parallax layers and four colour themes, at 30 fps
- Touch-only controls
- Endless levels built from hand-made chunks that are checked for fairness at build time
- Chiptune sound effects and a title jingle; the RGB LED flashes on pickups and hits
- High score, mute setting and touch calibration are saved on the board (no SD card needed)

<img width="1944" height="1464" alt="grid" src="https://github.com/user-attachments/assets/528abcdd-4186-41f8-84a8-f91756a54ab7" />

## Controls

| Action | How |
|---|---|
| Jump | Tap anywhere (except the bottom-left quarter). Hold for a higher jump |
| Double jump | Tap again in mid-air |
| Slide | Hold the **bottom-left quarter** of the screen |
| Pause | Tap the ❚❚ icon at the top right |

**Scoring**: 1 point per metre, seed 10, strawberry 50, golden strawberry 250.
Collect 5 strawberries in a row without getting hit and your next pickup
counts double. You have 3 lives.

## What you need

- An ESP32-2432S028R. Both versions work, and the display chip is detected automatically:
  - **USB-C + micro-USB** ("2USB"): usually an ST7789 display (the main development board)
  - **micro-USB only**: usually an ILI9341 display
- A USB data cable
- Optional: a small **8Ω speaker** on the 2-pin `SPEAK` connector
- [PlatformIO](https://platformio.org/): `brew install platformio`, or the VS Code extension
- No microSD card is needed

## Build and flash

```sh
pio run -e cyd -t upload      # build and flash the board
pio device monitor -e cyd     # serial console (115200): panel type, fps, free memory
pio test -e native            # desktop unit tests (no board needed)
```

If the board doesn't appear as a serial port (`/dev/cu.usbserial-*` or
`/dev/cu.wchusbserial*`), install the CH340 USB-serial driver.

### Build options

Add these to `build_flags` in `platformio.ini` under `[env:cyd]`:

| Flag | Effect |
|---|---|
| `-DCYD_TEST_PATTERN=1` | Boot into a colour test pattern and display speed test |
| `-DCYD_FPS_OVERLAY=1` | Show fps and worst frame time in the corner |
| `-DCYD_PANEL=ILI9341` / `ST7789` | Force a display type instead of auto-detecting |
| `-DCYD_ST7789_INVERT=true`, `-DCYD_ST7789_BGR=true` | Fix inverted or red/blue-swapped colours |
| `-DCYD_ROTATION=3` | Flip the screen 180° |
| `-DCYD_TFT_SPI_HZ=80000000` | Display SPI clock (after testing with the test pattern) |
| `-DCYD_AUDIO_FORCE_LEDC=1` | Use the simple one-voice sound output |

## Touch calibration

On first boot the game asks you to tap four targets. To redo it later,
**hold the BOOT button while powering on or pressing RESET**.

## Changing the art and levels

- Art: `assets_src/README.md` (indexed PNGs; edit with Aseprite, LibreSprite or Piskel)
- Levels: `assets_src/chunks/README.md` (ASCII maps, automatically checked for fairness)
- Sounds: `assets_src/sfx/README.md`

Everything in `assets_src/` is converted to C++ automatically when you build.

## Project layout

```
src/hal/     board code: display, panel detection, touch, audio, LED, storage
src/gfx/     strip renderer, palette banks, sprites, tilemap, font (hardware independent)
src/game/    game logic, physics, level generator, screens (hardware independent)
src/audio/   chiptune synth and sound effect data (hardware independent)
src/assets/  GENERATED from assets_src/ - don't edit
tools/       asset converters and the fairness checker
tools/art/   art generators for the detailed first-pass art
test/        desktop unit tests (pio test -e native)
openspec/    the spec, design and task list for this project
```

Desktop tests also render every screen to `.pio/screens/*.ppm`, so you can
check layouts without the board.
