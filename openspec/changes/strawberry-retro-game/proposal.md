## Why

The AITRIP ESP32-2432S028R ("Cheap Yellow Display") is a cheap, self-contained board with a 320×240 colour screen, a resistive touchscreen and a speaker output, which makes it a good fit for a small handheld arcade game. We want a polished, retro-style, strawberry-themed side-scroller that runs entirely on the stock board, with touch as the only input, so anyone can flash it and play with no extra hardware.

The XPT2046 touch controller reports only a **single touch point**, so the player can't hold a direction and press a button at the same time. An auto-scrolling runner, where the world moves on its own and touch triggers actions, suits this hardware far better than a free-movement platformer with an on-screen D-pad.

## What Changes

- New firmware project for the ESP32-2432S028R, built with PlatformIO (Arduino framework).
- A touch-controlled side-scrolling runner, **"Mia's Strawberry Adventure"**: the player character, **Mia** (a girl with brown hair in a pigtail, no hat), runs automatically through a garden world that scrolls right to left, collecting strawberries.
  - **Tap** to jump; **hold** for a higher jump (variable jump height). Tap again in mid-air for a double jump.
  - **Hold the bottom-left slide zone** to slide under flying hazards. (No swipe gestures: waiting to tell a swipe from a tap would delay every jump.)
  - Collect seeds, strawberries and golden strawberries for points; avoid hazards such as slugs, birds, thorny brambles, puddles, hanging vines (slide under them) and gaps between platforms.
  - Run distance and pickups make up the score; scroll speed and obstacle density rise over time.
  - Three lives with brief invulnerability after a hit.
- Endless, procedurally generated level made from hand-designed tile "chunks" (ground runs, raised platforms, gaps, obstacle clusters) stitched together, getting harder as you go.
- Retro presentation: pixel-art sprites and 16×16 tiles drawn at 2× scale, a limited PICO-8-style palette, a bitmap font, and **parallax scrolling** (sky, distant hills, hedge rows, foreground ground tiles).
- Changing setting as you go further: garden → strawberry field → greenhouse → sunset, by swapping palettes and backgrounds.
- Game flow: title screen → play → game over → high-score display, all driven by taps.
- Chiptune-style sound effects through the board's speaker output (jump, pickup, hit, game over).
- High score saved in on-board flash (NVS) so it survives power cycles.
- RGB LED flashes as feedback for key events. Optional, non-essential.

## Capabilities

### New Capabilities
- `display-rendering`: Driving the ILI9341/ST7789 display with smooth, tear-free side scrolling within the ESP32's RAM limits (no PSRAM): strip/sprite-based rendering, tile maps, parallax layers, sprite scaling, palette and bitmap text.
- `touch-input`: Reading and calibrating the XPT2046 resistive touchscreen; detecting touch-down, hold and release, and zone-based actions (jump vs slide) with low latency and reliable debouncing; tap zones for menus.
- `gameplay`: Game state machine (title, playing, game over); the runner's physics (gravity, variable and double jump, slide); camera and scrolling; obstacles, pickups and collisions; scoring, lives and difficulty ramp.
- `level-generation`: Building an endless level from tile chunks, with fairness rules (every gap and obstacle can always be cleared) and setting changes based on distance.
- `audio-feedback`: Simple tone/chiptune sound effects through the on-board speaker amplifier, with a mute option.
- `high-score-persistence`: Saving and loading the best score in NVS flash.

### Modified Capabilities
<!-- None: this is a new project with no existing specs. -->

## Impact

- **New code**: an entire PlatformIO project (`platformio.ini`, `src/`, and asset headers for sprites, tiles, level chunks and sounds).
- **Dependencies**: a graphics library (LovyanGFX preferred for its DMA and sprite support; TFT_eSPI as the alternative) configured for the CYD pin-out, and the XPT2046 touch driver (on its own SPI bus on the CYD). Preferences/NVS comes from the Arduino-ESP32 core.
- **Hardware constraints**: about 320KB of RAM with no PSRAM rules out a full 150KB 16-bit frame buffer, so scrolling must be rendered in horizontal strips (or as an 8-bit indexed buffer) and pushed via DMA. The target is 30+ FPS over a 40–80MHz SPI link. Display controller variants (ILI9341 vs ST7789) and differences in touch calibration between board revisions must be handled.
- **Toolchain**: PlatformIO CLI or VS Code extension; flashed over USB.
