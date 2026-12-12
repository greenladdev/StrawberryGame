# Detailed Art Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Render Mia's Strawberry Adventure at the panel's native 320×240 with 16-colour images in up to 16 palette banks, and replace the characters, objects, backgrounds and ground with a detailed first pass of art, without changing gameplay.

**Architecture:** The strip renderer switches from a 160-wide 4-bit index strip that is doubled on output to a 320-wide 8-bit strip (`bank × 16 + colour`) expanded 1:1 through a 256-entry palette. Game logic stays in 160×120 logical pixels; `GameScene` converts to screen pixels (`× 2`) when drawing. Art is generated as indexed PNGs by Python tools and packed by `tools/png2c.py` with a bank number per image and 4 × 256-colour setting palettes.

**Tech Stack:** C++17 (PlatformIO, Arduino-ESP32, LovyanGFX on device; native env + Unity for tests), Python 3 + Pillow for asset tools, `unittest` for tool tests.

**Spec:** `docs/superpowers/specs/2026-12-11-detailed-art-design.md`

**Branch:** `detailed-art` (already created from `vines-and-insects`).

---

## Conventions used in this plan

- **Logical pixels**: the 160×120 gameplay grid. Physics, hitboxes, entity positions, chunk data and `ui.h` button rectangles stay in logical pixels.
- **Screen pixels**: the 320×240 panel grid. `IndexStrip`, `drawSprite`, `fillRect`, `drawText`, `drawTilemap` and `drawRepeatingLayer` all work in screen pixels after Task 2.
- **Strip index**: one byte per screen pixel, `bank << 4 | colour`. Colour 0 of an image is transparent and is never written.
- Run the native tests with `pio test -e native`. The full run takes about 5 minutes because `test_level` alone takes about 4. For a single suite use `pio test -e native -f <suite>`. Commands that may exceed 2 minutes must run in the background.
- Run the tool tests with `python3 -m unittest discover -s tools -p "test_*.py" -v`.
- Each commit message ends with the line `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## File map

| File | Change | Responsibility |
|---|---|---|
| `src/gfx/screen.h` | Modify | Logical and screen dimensions, strip layout in screen rows |
| `src/gfx/palette.h`, `palette.cpp` | Modify | 256-entry palettes (16 banks × 16), blend and fade |
| `src/gfx/image.h`, `image.cpp` | Modify | `Image4` gains 16-bit size and a bank; 320-wide 8-bit `IndexStrip`; primitives write `bank << 4 \| colour` |
| `src/gfx/expand.h`, `expand.cpp` | Modify | 1:1 expansion of 8-bit indices through 256 colours |
| `src/gfx/renderer.h`, `renderer.cpp` | Modify | Strips in screen rows; overlay at double scale |
| `src/gfx/tilemap.h`, `tilemap.cpp` | Modify | Tile size taken from the tile image |
| `src/gfx/font.h`, `font.cpp` | Modify | Shadow offset of one logical pixel (`kScale` screen pixels) |
| `src/game/game.h` | Modify | `cameraScreenX()` for half-step scrolling; `debugSetSetting()` test hook |
| `src/game/scene.cpp` | Modify | Logical → screen conversion; five background layers |
| `tools/png2c.py` | Modify | Bank and scale per image; bank palette format; build checks |
| `tools/test_png2c.py` | Create | Unit tests for `png2c.py` |
| `tools/art/__init__.py` | Create | Package marker |
| `tools/art/common.py` | Create | Palette loading, grid helpers, dithering, PNG saving |
| `tools/art/backgrounds.py` | Create | Sky, clouds, far hills, near hills, hedge, ground tiles |
| `tools/art/objects.py` | Create | Pickups and hazards at 2× size |
| `tools/art/mia.py` | Create | Mia, 32×48 × 15 frames |
| `tools/make_placeholder_art.py` | Modify | Entry point; old generators kept for bank-0 UI images only |
| `assets_src/assets.json` | Modify | `bank` and `scale` per image; new layer images |
| `assets_src/palettes.json` | Modify | Bank format |
| `assets_src/sprites/*.png`, `assets_src/tiles/*.png` | Regenerate | New art |
| `test/test_gfx/test_main.cpp` | Modify | Tests for the new renderer |
| `test/test_game/test_main.cpp` | Modify | Half-step camera test |
| `test/test_scene/test_main.cpp` | Modify | Screen-row assertions; per-setting and lineup screenshots |
| `assets_src/README.md`, `README.md` | Modify | Document banks, sizes and the new look |

---

## Phase A: new renderer, today's art

### Task 1: Capture reference screenshots of the current game

These are compared byte for byte after Task 2 to prove the new renderer draws today's art identically.

**Files:** none changed.

- [ ] **Step 1: Render the current screens**

Run: `pio test -e native -f test_scene`
Expected: `2 test cases: 2 succeeded`.

- [ ] **Step 2: Save them as the reference set**

```bash
rm -rf .pio/golden && mkdir -p .pio/golden && cp .pio/screens/*.ppm .pio/golden/ && ls .pio/golden
```

Expected: `1_title.ppm 2_play_start.ppm 3_play_jump.ppm 4_paused.ppm 5_game_over.ppm`. `.pio/` is ignored by git, so nothing is committed.

### Task 2: Full-resolution strip renderer with palette banks

This is one atomic change: the strip, the primitives, the palette size and the scene all depend on each other, and the project doesn't compile in between. The commit happens at the end of the task.

**Files:**
- Modify: `src/gfx/screen.h`, `src/gfx/palette.h`, `src/gfx/palette.cpp`, `src/gfx/image.h`, `src/gfx/image.cpp`, `src/gfx/expand.h`, `src/gfx/expand.cpp`, `src/gfx/renderer.h`, `src/gfx/renderer.cpp`, `src/gfx/tilemap.h`, `src/gfx/tilemap.cpp`, `src/gfx/font.h`, `src/gfx/font.cpp`, `src/game/scene.cpp`, `tools/png2c.py`, `assets_src/assets.json`
- Test: `test/test_gfx/test_main.cpp`, `test/test_scene/test_main.cpp`

- [ ] **Step 1: Write the new renderer tests in `test/test_gfx/test_main.cpp`**

Replace these tests: `test_single_logical_pixel_becomes_2x2_block`, `test_mia_colours_preserved`, `test_sprite_transparency_flip_and_clip`, `test_renderer_skips_clean_hud`. Keep the others. The full new file:

```cpp
#include <unity.h>
#include <string.h>

#include "gfx/expand.h"
#include "gfx/font.h"
#include "gfx/image.h"
#include "gfx/palette.h"
#include "gfx/renderer.h"
#include "gfx/tilemap.h"

using namespace gfx;

void setUp() {}
void tearDown() {}

// ---- 1:1 expansion through 256 colours ----------------------------------------
void test_expand_maps_every_index_one_to_one() {
    static uint8_t idx[kScreenW * 2];
    for (int i = 0; i < kScreenW * 2; ++i) idx[i] = (uint8_t)i;   // 0..255, 0..63 again
    static Palette p{};
    for (int i = 0; i < kPaletteSize; ++i) p.c[i] = (uint16_t)(0x1000 + i);
    static uint16_t out[kScreenW * 2];
    expandStrip(idx, 2, toPanelPalette(p), out);
    TEST_ASSERT_EQUAL_HEX16(swap16(0x1000), out[0]);
    TEST_ASSERT_EQUAL_HEX16(swap16(0x1000 + 255), out[255]);
    TEST_ASSERT_EQUAL_HEX16(swap16(0x1000 + 0x40), out[kScreenW + 0]);   // index 320 & 0xFF = 64
}

// ---- parallax ----------------------------------------------------------------
void test_parallax_ratios() {
    TEST_ASSERT_EQUAL(8, layerScroll(8, 0) - layerScroll(0, 0));
    TEST_ASSERT_EQUAL(4, layerScroll(8, 1) - layerScroll(0, 1));
    TEST_ASSERT_EQUAL(2, layerScroll(8, 2) - layerScroll(0, 2));
}

// ---- palettes ----------------------------------------------------------------
void test_palette_blend_endpoints() {
    const uint16_t a = rgb565(10, 200, 30), b = rgb565(250, 20, 100);
    TEST_ASSERT_EQUAL_HEX16(a, blend565(a, b, 0));
    TEST_ASSERT_EQUAL_HEX16(b, blend565(a, b, 256));
}

void test_palette_fade_reaches_target_exactly_in_all_256_entries() {
    static Palette a{}, b{};
    for (int i = 0; i < kPaletteSize; ++i) { a.c[i] = rgb565(0, 0, 0); b.c[i] = rgb565(255, 128, 64); }
    PaletteFader f;
    f.set(a);
    f.fadeTo(b, 30);
    for (int i = 0; i < 15; ++i) f.tick();
    TEST_ASSERT_TRUE(f.fading());
    TEST_ASSERT_NOT_EQUAL(a.c[255], f.current().c[255]);
    TEST_ASSERT_NOT_EQUAL(b.c[255], f.current().c[255]);
    for (int i = 0; i < 15; ++i) f.tick();
    TEST_ASSERT_FALSE(f.fading());
    TEST_ASSERT_EQUAL_MEMORY(b.c, f.current().c, sizeof b.c);
}

void test_bank_index() {
    TEST_ASSERT_EQUAL(0x00, bankIndex(0, 0));
    TEST_ASSERT_EQUAL(0x1F, bankIndex(1, 15));
    TEST_ASSERT_EQUAL(0xB3, bankIndex(11, 3));
}

// ---- sprite blit ---------------------------------------------------------------
static const uint8_t kSprite2x2[] = {0x10, 0x23};   // row0: 1,0  row1: 2,3
void test_sprite_writes_bank_skips_zero_flips_and_clips() {
    Image4 img{2, 2, 1, 5, kSprite2x2};   // bank 5
    static IndexStrip s;
    s.y0 = 10; s.h = 4;
    fillRows(s, 10, 4, 9);
    drawSprite(s, img, 0, 0, 10);
    TEST_ASSERT_EQUAL(0x51, s.row(10)[0]);
    TEST_ASSERT_EQUAL(9, s.row(10)[1]);    // colour 0 is transparent
    TEST_ASSERT_EQUAL(0x53, s.row(11)[1]);
    drawSprite(s, img, 0, 4, 10, /*flip=*/true);
    TEST_ASSERT_EQUAL(9, s.row(10)[4]);
    TEST_ASSERT_EQUAL(0x51, s.row(10)[5]);
    drawSprite(s, img, 0, -1, 9);          // clipped above and left
    TEST_ASSERT_EQUAL(0x53, s.row(10)[0]);
    drawSprite(s, img, 0, kScreenW - 1, 10);   // clipped right
    TEST_ASSERT_EQUAL(0x51, s.row(10)[kScreenW - 1]);
}

void test_strip_is_full_screen_width() {
    static IndexStrip s;
    s.y0 = 0; s.h = 1;
    fillRows(s, 0, 1, 0);
    fillRect(s, kScreenW - 3, 0, 10, 1, 7);   // clipped at the right edge
    TEST_ASSERT_EQUAL(7, s.row(0)[kScreenW - 1]);
    TEST_ASSERT_EQUAL(0, s.row(0)[kScreenW - 4]);
}

static const uint8_t kLayer4x1[] = {0x12, 0x03};   // 1,2,0,3
void test_repeating_layer_wraps_and_uses_bank() {
    Image4 img{4, 1, 1, 7, kLayer4x1};
    static IndexStrip s;
    s.y0 = 0; s.h = 1;
    fillRows(s, 0, 1, 9);
    drawRepeatingLayer(s, img, 0, 1);   // starts at source x 1
    TEST_ASSERT_EQUAL(0x72, s.row(0)[0]);
    TEST_ASSERT_EQUAL(9, s.row(0)[1]);     // transparent
    TEST_ASSERT_EQUAL(0x73, s.row(0)[2]);
    TEST_ASSERT_EQUAL(0x71, s.row(0)[3]);  // wrapped
}

// ---- tilemap -----------------------------------------------------------------
static uint8_t kTiles[2 * 128];   // tile 0 unused, tile 1 solid colour 5
struct Ground : TileSource {
    uint8_t tileAt(int col, int row) const override { return (row == 1 && col % 2 == 0) ? 1 : 0; }
};
void test_tilemap_uses_tile_image_size_and_scrolls() {
    memset(kTiles + 128, 0x55, 128);
    Image4 tiles{16, 16, 2, 0, kTiles};
    Ground g;
    static IndexStrip s;
    s.y0 = 16; s.h = 16;
    fillRows(s, 16, 16, 0);
    drawTilemap(s, tiles, g, 2, /*cameraX=*/8, /*worldTopY=*/0);
    TEST_ASSERT_EQUAL(5, s.row(16)[0]);
    TEST_ASSERT_EQUAL(5, s.row(16)[7]);
    TEST_ASSERT_EQUAL(0, s.row(16)[8]);
    TEST_ASSERT_EQUAL(5, s.row(16)[24]);
    TEST_ASSERT_EQUAL(5, s.row(16)[kScreenW - 8]);   // tiles reach the right edge of a 320 strip
}

// ---- font --------------------------------------------------------------------
void test_text_width_and_draw() {
    TEST_ASSERT_EQUAL(4 * 3 - 1, textWidth("ABC"));
    static IndexStrip s;
    s.y0 = 0; s.h = 8;
    fillRows(s, 0, 8, 0);
    drawText(s, 0, 0, "1", 7);
    TEST_ASSERT_EQUAL(7, s.row(0)[1]);
    TEST_ASSERT_EQUAL(0, s.row(0)[0]);
    TEST_ASSERT_EQUAL(7, s.row(4)[0]);
}

void test_text_shadow_offset_is_one_logical_pixel() {
    static IndexStrip s;
    s.y0 = 0; s.h = 16;
    fillRows(s, 0, 16, 0);
    drawTextShadow(s, 0, 0, ".", 7, 3, 2);   // '.' = one block at row 4, col 1
    TEST_ASSERT_EQUAL(7, s.row(8)[2]);
    TEST_ASSERT_EQUAL(3, s.row(8 + kScale + 1)[2 + kScale + 1]);
}

// ---- renderer --------------------------------------------------------------------
struct FakePresenter : Presenter {
    uint16_t bufs[2][kPanelW * kMaxStripRows];
    int pushes = 0, panelRows = 0;
    uint16_t* buffer(int i) override { return bufs[i]; }
    void push(int y, int rows, int) override { ++pushes; panelRows += rows; (void)y; }
};
struct FlatScene : Scene {
    Palette p{};
    bool dirty = false;
    void drawStrip(IndexStrip& s) override { fillRows(s, s.y0, s.h, 1); }
    bool hudDirty() const override { return dirty; }
    const Palette& palette() const override { return p; }
};
void test_renderer_skips_clean_hud() {
    static FakePresenter fp;
    static Renderer r(fp);
    static FlatScene sc;
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(1 + kPlayfieldStrips, r.lastStripCount());
    TEST_ASSERT_EQUAL(kPanelH, fp.panelRows);
    fp.panelRows = 0;
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(kPlayfieldStrips, r.lastStripCount());
    TEST_ASSERT_EQUAL(kPanelH - kHudH, fp.panelRows);
    sc.dirty = true;
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(1 + kPlayfieldStrips, r.lastStripCount());
}

void test_renderer_memory_budget() {
    const int total = Renderer::kIndexBytes + 2 * Renderer::kPanelBufferBytes;
    TEST_ASSERT_LESS_OR_EQUAL(64 * 1024, total);
    TEST_ASSERT_EQUAL(kPanelW * kMaxStripRows * 2, Renderer::kPanelBufferBytes);   // unchanged on device
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_expand_maps_every_index_one_to_one);
    RUN_TEST(test_parallax_ratios);
    RUN_TEST(test_palette_blend_endpoints);
    RUN_TEST(test_palette_fade_reaches_target_exactly_in_all_256_entries);
    RUN_TEST(test_bank_index);
    RUN_TEST(test_sprite_writes_bank_skips_zero_flips_and_clips);
    RUN_TEST(test_strip_is_full_screen_width);
    RUN_TEST(test_repeating_layer_wraps_and_uses_bank);
    RUN_TEST(test_tilemap_uses_tile_image_size_and_scrolls);
    RUN_TEST(test_text_width_and_draw);
    RUN_TEST(test_text_shadow_offset_is_one_logical_pixel);
    RUN_TEST(test_renderer_skips_clean_hud);
    RUN_TEST(test_renderer_memory_budget);
    return UNITY_END();
}
```

- [ ] **Step 2: Run the tests and confirm they fail to compile**

Run: `pio test -e native -f test_gfx`
Expected: compile errors such as `'kScreenW' was not declared` and `'bankIndex' was not declared`.

- [ ] **Step 3: Replace `src/gfx/screen.h`**

```cpp
// Screen layout. Gameplay uses a 160x120 logical grid; everything is drawn on
// the native 320x240 panel grid ("screen pixels"), 2 screen px per logical px.
#pragma once
#include <stdint.h>

namespace gfx {

constexpr int kLogicalW = 160;
constexpr int kLogicalH = 120;
constexpr int kScale = 2;                      // screen px per logical px
constexpr int kScreenW = kLogicalW * kScale;   // 320
constexpr int kScreenH = kLogicalH * kScale;   // 240
constexpr int kPanelW = kScreenW;
constexpr int kPanelH = kScreenH;

// Top HUD band (redrawn only when dirty) and the scrolling playfield below it,
// in screen rows.
constexpr int kHudH = 16 * kScale;                    // 32
constexpr int kPlayfieldY = kHudH;
constexpr int kPlayfieldH = kScreenH - kHudH;         // 208

// Playfield strips: 8 x 26 rows. The HUD band is its own strip.
constexpr int kStripRows = 13 * kScale;               // 26
constexpr int kPlayfieldStrips = kPlayfieldH / kStripRows;   // 8
static_assert(kPlayfieldStrips * kStripRows == kPlayfieldH, "strips must tile playfield");
constexpr int kMaxStripRows = (kHudH > kStripRows) ? kHudH : kStripRows;   // 32

}  // namespace gfx
```

- [ ] **Step 4: Replace `src/gfx/palette.h` and `src/gfx/palette.cpp`**

`palette.h`:

```cpp
// 256-colour RGB565 palettes: 16 banks of 16 colours. A strip index is
// bank * 16 + colour. Each setting supplies a full 256-colour palette.
#pragma once
#include <stdint.h>

namespace gfx {

constexpr int kBankSize = 16;
constexpr int kBankCount = 16;
constexpr int kPaletteSize = kBankSize * kBankCount;   // 256

constexpr uint8_t bankIndex(int bank, int colour) { return (uint8_t)((bank << 4) | colour); }

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

struct Palette {
    uint16_t c[kPaletteSize];
};

// Linear blend: t = 0 -> a, t = 256 -> b (per channel, in RGB565 space).
uint16_t blend565(uint16_t a, uint16_t b, int t);
Palette blendPalettes(const Palette& a, const Palette& b, int t);

// Runs a palette fade over a fixed number of ticks.
class PaletteFader {
public:
    void set(const Palette& p);                    // jump, no fade
    void fadeTo(const Palette& target, int ticks);
    void tick();
    bool fading() const { return _elapsed < _duration; }
    const Palette& current() const { return _current; }
    const Palette& target() const { return _to; }

private:
    Palette _from{}, _to{}, _current{};
    int _duration = 0, _elapsed = 0;
};

}  // namespace gfx
```

`palette.cpp`: delete `withMiaColours` (Mia's colours now live in their own bank) and keep the rest unchanged. The file becomes:

```cpp
#include "palette.h"

namespace gfx {

uint16_t blend565(uint16_t a, uint16_t b, int t) {
    if (t <= 0) return a;
    if (t >= 256) return b;
    const int ar = a >> 11, ag = (a >> 5) & 0x3F, ab = a & 0x1F;
    const int br = b >> 11, bg = (b >> 5) & 0x3F, bb = b & 0x1F;
    const int r = ar + (((br - ar) * t) >> 8);
    const int g = ag + (((bg - ag) * t) >> 8);
    const int bl = ab + (((bb - ab) * t) >> 8);
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

Palette blendPalettes(const Palette& a, const Palette& b, int t) {
    Palette out;
    for (int i = 0; i < kPaletteSize; ++i) out.c[i] = blend565(a.c[i], b.c[i], t);
    return out;
}

void PaletteFader::set(const Palette& p) {
    _from = _to = _current = p;
    _duration = _elapsed = 0;
}

void PaletteFader::fadeTo(const Palette& target, int ticks) {
    if (ticks <= 0) { set(target); return; }
    _from = _current;
    _to = target;
    _duration = ticks;
    _elapsed = 0;
}

void PaletteFader::tick() {
    if (!fading()) return;
    ++_elapsed;
    _current = (_elapsed >= _duration) ? _to
                                       : blendPalettes(_from, _to, (_elapsed * 256) / _duration);
}

}  // namespace gfx
```

- [ ] **Step 5: Replace `src/gfx/image.h` and `src/gfx/image.cpp`**

`image.h`:

```cpp
// 4bpp images tagged with a palette bank, a screen-width 8-bit index strip,
// and drawing primitives. Coordinates are screen pixels (320x240).
#pragma once
#include <stdint.h>
#include "palette.h"
#include "screen.h"

namespace gfx {

// 4 bits per pixel, two pixels per byte (high nibble = left pixel). Colour 0
// is transparent. Frames are stored one after another. Pixels are drawn as
// bank * 16 + colour.
struct Image4 {
    uint16_t w, h;
    uint8_t frames;
    uint8_t bank;
    const uint8_t* data;

    int frameBytes() const { return (w * h + 1) / 2; }
    uint8_t pixel(int frame, int x, int y) const {
        const int i = y * w + x;
        const uint8_t b = data[frame * frameBytes() + (i >> 1)];
        return (i & 1) ? (b & 0x0F) : (b >> 4);
    }
};

// Index buffer for one horizontal strip of the screen: one byte per pixel,
// bank * 16 + colour.
struct IndexStrip {
    uint8_t px[kScreenW * kMaxStripRows];
    int y0 = 0;   // screen y of the first row
    int h = 0;    // rows in this strip

    bool coversRow(int y) const { return y >= y0 && y < y0 + h; }
    uint8_t* row(int y) { return &px[(y - y0) * kScreenW]; }
};

// `index` is a full strip index (bank * 16 + colour).
void fillRows(IndexStrip& s, int y, int h, uint8_t index);
void fillRect(IndexStrip& s, int x, int y, int w, int h, uint8_t index);

// Draws a sprite frame; colour 0 is transparent. `flip` mirrors horizontally.
void drawSprite(IndexStrip& s, const Image4& img, int frame, int x, int y, bool flip = false);

// Draws a horizontally repeating background image at screen row `y`,
// scrolled left by `scrollX` pixels. Colour 0 is transparent.
void drawRepeatingLayer(IndexStrip& s, const Image4& img, int y, int scrollX);

// Parallax: how far a layer scrolls for a camera position.
// shift 0 = tilemap (1x), 1 = 1/2, 2 = 1/4, 3 = 1/8, 4 = 1/16.
constexpr int layerScroll(int cameraX, int shift) { return cameraX >> shift; }

}  // namespace gfx
```

`image.cpp`:

```cpp
#include "image.h"
#include <string.h>

namespace gfx {

void fillRows(IndexStrip& s, int y, int h, uint8_t index) {
    fillRect(s, 0, y, kScreenW, h, index);
}

void fillRect(IndexStrip& s, int x, int y, int w, int h, uint8_t index) {
    int y1 = y + h, x1 = x + w;
    if (y < s.y0) y = s.y0;
    if (y1 > s.y0 + s.h) y1 = s.y0 + s.h;
    if (x < 0) x = 0;
    if (x1 > kScreenW) x1 = kScreenW;
    if (x >= x1) return;
    for (int yy = y; yy < y1; ++yy) memset(s.row(yy) + x, index, x1 - x);
}

void drawSprite(IndexStrip& s, const Image4& img, int frame, int x, int y, bool flip) {
    int sy0 = 0, sy1 = img.h;
    if (y + sy0 < s.y0) sy0 = s.y0 - y;
    if (y + sy1 > s.y0 + s.h) sy1 = s.y0 + s.h - y;
    if (sy0 >= sy1 || x >= kScreenW || x + img.w <= 0) return;

    const uint8_t base = (uint8_t)(img.bank << 4);
    const int sx0 = x < 0 ? -x : 0;
    const int sx1 = (x + img.w > kScreenW) ? kScreenW - x : img.w;
    for (int sy = sy0; sy < sy1; ++sy) {
        uint8_t* dst = s.row(y + sy);
        for (int sx = sx0; sx < sx1; ++sx) {
            const int srcX = flip ? (img.w - 1 - sx) : sx;
            const uint8_t c = img.pixel(frame, srcX, sy);
            if (c) dst[x + sx] = base | c;
        }
    }
}

void drawRepeatingLayer(IndexStrip& s, const Image4& img, int y, int scrollX) {
    const int r0 = y < s.y0 ? s.y0 - y : 0;
    const int r1 = (y + img.h > s.y0 + s.h) ? s.y0 + s.h - y : img.h;
    if (r0 >= r1) return;
    const uint8_t base = (uint8_t)(img.bank << 4);
    int start = scrollX % img.w;
    if (start < 0) start += img.w;
    for (int r = r0; r < r1; ++r) {
        uint8_t* dst = s.row(y + r);
        int sx = start;
        for (int x = 0; x < kScreenW; ++x) {
            const uint8_t c = img.pixel(0, sx, r);
            if (c) dst[x] = base | c;
            if (++sx == img.w) sx = 0;
        }
    }
}

}  // namespace gfx
```

- [ ] **Step 6: Replace `src/gfx/expand.h` and `src/gfx/expand.cpp`**

`expand.h`:

```cpp
#pragma once
#include <stdint.h>
#include "palette.h"

namespace gfx {

// Byte-swapped RGB565 (the order the panel expects over SPI).
inline uint16_t swap16(uint16_t v) { return (uint16_t)((v << 8) | (v >> 8)); }

struct PanelPalette {
    uint16_t c[kPaletteSize];   // byte-swapped
};
PanelPalette toPanelPalette(const Palette& p);

// Maps `rows` screen rows of 320 strip indices to panel pixels, one to one.
void expandStrip(const uint8_t* idx, int rows, const PanelPalette& pal, uint16_t* out);

}  // namespace gfx
```

`expand.cpp`:

```cpp
#include "expand.h"
#include "screen.h"

namespace gfx {

PanelPalette toPanelPalette(const Palette& p) {
    PanelPalette out;
    for (int i = 0; i < kPaletteSize; ++i) out.c[i] = swap16(p.c[i]);
    return out;
}

void expandStrip(const uint8_t* idx, int rows, const PanelPalette& pal, uint16_t* out) {
    const int n = rows * kScreenW;
    for (int i = 0; i < n; ++i) out[i] = pal.c[idx[i]];
}

}  // namespace gfx
```

- [ ] **Step 7: Update `src/gfx/renderer.h` and `src/gfx/renderer.cpp`**

In `renderer.h`, change the presenter buffer comment and the buffer size constant:

```cpp
    virtual uint16_t* buffer(int i) = 0;   // i = 0 or 1; kPanelW x kMaxStripRows
```

```cpp
    // Strips pushed in the last frame (HUD skipped => 8, else 9).
    int lastStripCount() const { return _lastStrips; }
    // Bytes of renderer-owned buffers (the index strip; panel buffers are the presenter's).
    static constexpr int kIndexBytes = sizeof(IndexStrip);
    static constexpr int kPanelBufferBytes = kPanelW * kMaxStripRows * 2;   // each
```

Replace `renderer.cpp`:

```cpp
#include "renderer.h"
#include "font.h"

namespace gfx {

void Renderer::renderStrip(Scene& scene, const PanelPalette& pal, int y0, int rows, bool last) {
    _strip.y0 = y0;
    _strip.h = rows;
    scene.drawStrip(_strip);
    if (last && _overlay) {
        const int y = kScreenH - (kFontCellH + 1) * kScale;
        fillRect(_strip, 0, y - kScale, textWidth(_overlay, kScale) + 2 * kScale,
                 (kFontCellH + 1) * kScale, 15);
        drawText(_strip, kScale, y, _overlay, 11, kScale);
    }
    uint16_t* out = _presenter.buffer(_next);
    expandStrip(_strip.px, rows, pal, out);
    _presenter.push(y0, rows, _next);
    _next ^= 1;
    ++_lastStrips;
}

void Renderer::renderFrame(Scene& scene) {
    const PanelPalette pal = toPanelPalette(scene.palette());
    _lastStrips = 0;
    _presenter.beginFrame();
    if (_forceHud || scene.hudDirty()) {
        renderStrip(scene, pal, 0, kHudH, false);
        _forceHud = false;
    }
    for (int i = 0; i < kPlayfieldStrips; ++i) {
        renderStrip(scene, pal, kPlayfieldY + i * kStripRows, kStripRows,
                    i == kPlayfieldStrips - 1);
    }
    _presenter.endFrame();
}

}  // namespace gfx
```

`toPanelPalette` now builds 256 entries (512 bytes) once per frame instead of 16; that is about 256 loads and stores, negligible next to composition.

- [ ] **Step 8: Update `src/gfx/tilemap.h` and `src/gfx/tilemap.cpp`**

In `tilemap.h`, change the comment on `drawTilemap`:

```cpp
// Draws the visible part of a tilemap. `tiles` stores one square tile per
// frame (frame N = tile id N); the tile size is tiles.w. `cameraX` is the
// world x (screen px) at the left screen edge; `worldTopY` is the screen y
// where world row 0 starts.
```

Replace `tilemap.cpp`:

```cpp
#include "tilemap.h"

namespace gfx {

static int floorDiv(int a, int b) { return (a >= 0) ? a / b : -((-a + b - 1) / b); }

void drawTilemap(IndexStrip& s, const Image4& tiles, const TileSource& map, int rows,
                 int cameraX, int worldTopY) {
    const int ts = tiles.w;
    const int firstCol = floorDiv(cameraX, ts);
    const int offsetX = cameraX - firstCol * ts;   // 0..ts-1
    const int cols = kScreenW / ts + 2;

    // Only the tile rows that overlap this strip.
    int r0 = floorDiv(s.y0 - worldTopY, ts);
    int r1 = floorDiv(s.y0 + s.h - 1 - worldTopY, ts);
    if (r0 < 0) r0 = 0;
    if (r1 >= rows) r1 = rows - 1;

    for (int r = r0; r <= r1; ++r) {
        const int y = worldTopY + r * ts;
        for (int c = 0; c < cols; ++c) {
            const uint8_t id = map.tileAt(firstCol + c, r);
            if (id == 0 || id >= tiles.frames) continue;
            drawSprite(s, tiles, id, c * ts - offsetX, y);
        }
    }
}

}  // namespace gfx
```

- [ ] **Step 9: Update the text shadow in `src/gfx/font.h` and `src/gfx/font.cpp`**

In `font.h`, replace the `drawTextShadow` comment:

```cpp
// Draws text with a drop shadow in `shadow` (drawn first), offset by one
// logical pixel (kScale screen pixels) at any scale.
```

In `font.cpp`, add `#include "screen.h"` after `#include "font.h"`, and change `drawTextShadow` to:

```cpp
int drawTextShadow(IndexStrip& s, int x, int y, const char* text, uint8_t colour,
                   uint8_t shadow, int scale) {
    drawText(s, x + kScale, y + kScale, text, shadow, scale);
    return drawText(s, x, y, text, colour, scale);
}
```

- [ ] **Step 10: Run the gfx tests**

Run: `pio test -e native -f test_gfx`
Expected: still fails to build, now in `src/game/scene.cpp` (remap-free `drawSprite` is fine, but `kLogicalW` row widths and the old `Image4` initialisers in `src/assets/assets.cpp` are wrong). Continue with the next steps.

- [ ] **Step 11: Teach `tools/png2c.py` the `scale` and `bank` fields**

In `load_image(entry)`, after the `img.mode` check, upscale when `scale` is given. Replace the start of the function down to `frames = img.width // fw` with:

```python
def load_image(entry):
    path = os.path.join(SRC, entry["file"])
    img = Image.open(path)
    if img.mode != "P":
        raise AssetError(f"{entry['file']}: must be an indexed (palette) PNG, got mode {img.mode}")
    scale = entry.get("scale", 1)
    if scale != 1:
        img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
    fw, fh = entry["frame_w"] * scale, entry["frame_h"] * scale
    if fw % 2:
        raise AssetError(f"{entry['file']}: frame width {fw} must be even")
    if img.height != fh:
        raise AssetError(f"{entry['file']}: height {img.height} != frame_h {fh}")
    if img.width % fw:
        raise AssetError(f"{entry['file']}: width {img.width} is not a multiple of frame_w {fw}")
    frames = img.width // fw
```

In `main()`, emit the bank in the `Image4` initialiser. Replace:

```python
        c.append(f"const gfx::Image4 {name} = {{{w}, {hh}, {n}, {name}_data}};")
```

with:

```python
        bank = e.get("bank", 0)
        c.append(f"const gfx::Image4 {name} = {{{w}, {hh}, {n}, {bank}, {name}_data}};")
```

`frame_w`/`frame_h` in `assets.json` keep describing the PNG on disk; `scale` says how much the build enlarges it.

- [ ] **Step 12: Mark every image `"scale": 2` in `assets_src/assets.json`**

Every entry gets `"scale": 2`. For example:

```json
    {"name": "mia",         "file": "sprites/mia.png",        "frame_w": 16,  "frame_h": 24, "scale": 2},
```

Do the same for all 19 entries (`mia` through `mid_hedge`).

- [ ] **Step 13: Convert `src/game/scene.cpp` to screen pixels**

Replace the whole file with the version below. It draws exactly what it drew before: every logical coordinate is multiplied by `kScale`, text uses twice the scale, and the sky dither is evaluated per logical pixel. Layer scrolls are computed in logical pixels and then doubled, so the output matches the reference screenshots byte for byte (half-step scrolling comes in Task 3).

```cpp
#include "scene.h"

#include <stdio.h>
#include <string.h>

#include "assets/assets.h"
#include "gfx/font.h"
#include "gfx/tilemap.h"
#include "ui.h"

namespace mia {
namespace {

using gfx::IndexStrip;

// Bank-0 palette indices (see assets_src/README.md).
constexpr uint8_t kSky = 0, kHorizon = 1, kRed = 8, kDarkRed = 9, kGold = 10, kWhite = 11,
                  kOutline = 15;

// Logical layout.
constexpr int kPlayfieldYL = gfx::kPlayfieldY / gfx::kScale;   // 16
constexpr int kWorldTopY = kPlayfieldYL - 8;                   // logical y of world y 0
constexpr int kFarHillsY = 44;
constexpr int kHedgeY = 70;

// Logical -> screen pixels.
constexpr int S(int v) { return v * gfx::kScale; }

void rectL(IndexStrip& s, int x, int y, int w, int h, uint8_t c) {
    gfx::fillRect(s, S(x), S(y), S(w), S(h), c);
}
void spriteL(IndexStrip& s, const gfx::Image4& img, int frame, int x, int y) {
    gfx::drawSprite(s, img, frame, S(x), S(y));
}
void textL(IndexStrip& s, int x, int y, const char* t, uint8_t c, int scale = 1) {
    gfx::drawText(s, S(x), S(y), t, c, S(scale));
}
void textShadowL(IndexStrip& s, int x, int y, const char* t, uint8_t c, uint8_t sh, int scale = 1) {
    gfx::drawTextShadow(s, S(x), S(y), t, c, sh, S(scale));
}
void centredText(IndexStrip& s, int y, const char* t, uint8_t c, int scale = 1, int shadow = -1) {
    const int x = (gfx::kLogicalW - gfx::textWidth(t, scale)) / 2;
    if (shadow >= 0) textShadowL(s, x, y, t, c, (uint8_t)shadow, scale);
    else textL(s, x, y, t, c, scale);
}

class LevelTiles : public gfx::TileSource {
public:
    explicit LevelTiles(const Level& l) : _l(l) {}
    uint8_t tileAt(int col, int row) const override { return _l.tile(col, row); }
private:
    const Level& _l;
};

}  // namespace

void GameScene::prepare() {
    const GameState st = _g.state();
    const bool play = st == GameState::Playing || st == GameState::Paused || st == GameState::GameOver;
    if (!play) {
        _hudDirty = true;   // title / calibration draw world art in the HUD band
    } else {
        _hudDirty = st != _lastState || _g.score().total() != _lastScore ||
                    _g.lives() != _lastLives || _g.score().metres() != _lastMetres ||
                    _g.paletteFading();
    }
    _lastState = st;
    _lastScore = _g.score().total();
    _lastLives = _g.lives();
    _lastMetres = _g.score().metres();
}

void GameScene::drawStrip(IndexStrip& s) {
    const GameState st = _g.state();
    switch (st) {
    case GameState::Calibrate:
        gfx::fillRows(s, s.y0, s.h, kOutline);   // the calibration screen draws itself
        return;
    case GameState::Title:
        drawWorld(s, false);
        drawTitle(s);
        return;
    default:
        if (s.y0 < gfx::kHudH) {
            drawHud(s);
            return;
        }
        drawWorld(s, true);
        if (st == GameState::Playing && _g.firstRun() && _g.score().metres() < 120) drawSlideHint(s);
        if (st == GameState::Paused) drawPause(s);
        if (st == GameState::GameOver) drawGameOver(s);
        return;
    }
}

void GameScene::drawWorld(IndexStrip& s, bool clipHud) {
    (void)clipHud;
    const int cam = _g.cameraX();
    const int camS = S(cam);   // camera in screen px

    // Sky: plain, a dithered band, then the paler horizon (evaluated per logical pixel).
    for (int y = s.y0; y < s.y0 + s.h; ++y) {
        uint8_t* row = s.row(y);
        const int ly = y / gfx::kScale;
        if (ly < 40) {
            memset(row, kSky, gfx::kScreenW);
        } else if (ly < 48) {
            for (int x = 0; x < gfx::kScreenW; ++x) {
                const int lx = x / gfx::kScale;
                row[x] = (((lx + ly) & 1) && ly >= 40 + ((lx * 7) & 3) * 2) ? kHorizon : kSky;
            }
        } else {
            memset(row, kHorizon, gfx::kScreenW);
        }
    }

    gfx::drawRepeatingLayer(s, assets::far_hills, S(kFarHillsY), S(gfx::layerScroll(cam, 2)));
    gfx::drawRepeatingLayer(s, assets::mid_hedge, S(kHedgeY), S(gfx::layerScroll(cam, 1)));

    LevelTiles tiles(_g.level());
    gfx::drawTilemap(s, assets::tiles, tiles, WORLD_ROWS, camS, S(kWorldTopY));

    // Entities (positions in logical px, drawn in screen px).
    const EntityPool& pool = _g.entities();
    for (int i = 0; i < EntityPool::kSize; ++i) {
        const Entity& e = pool[i];
        if (!e.active()) continue;
        const int x = S(e.x) - camS, y = S(e.y + kWorldTopY);
        switch (e.type) {
        case EntityType::Seed: gfx::drawSprite(s, assets::seed, 0, x, y); break;
        case EntityType::Strawberry:
            gfx::drawSprite(s, assets::strawberry, 0, x, y + S(((_g.tick() + e.col * 5) >> 3) & 1));
            break;
        case EntityType::Golden:
            gfx::drawSprite(s, assets::golden, 0, x, y + S(((_g.tick() + e.col * 5) >> 3) & 1));
            break;
        case EntityType::Slug: gfx::drawSprite(s, assets::slug, (e.age >> 3) & 1, x, y); break;
        case EntityType::Bird:
            gfx::drawSprite(s, assets::bird, (_g.tick() / 5) & 1, x, y + S(birdBob(_g.tick())));
            break;
        case EntityType::Bramble: gfx::drawSprite(s, assets::bramble, 0, x, y); break;
        case EntityType::Puddle: gfx::drawSprite(s, assets::puddle, 0, x, y); break;
        case EntityType::Vine: {
            // Tip (frame 1) with stem segments (frame 0) stacked up off the top.
            const int sway = S(((_g.tick() + e.col * 7) >> 4) & 1);
            const int seg = assets::vine.h;
            gfx::drawSprite(s, assets::vine, 1, x + sway, y);
            for (int sy = y - seg; sy > gfx::kPlayfieldY - seg; sy -= seg)
                gfx::drawSprite(s, assets::vine, 0, x, sy);
            break;
        }
        case EntityType::Beetle:
            gfx::drawSprite(s, assets::beetle, e.moveT >= 0 ? (e.age >> 2) & 1 : 0, x, y);
            break;
        case EntityType::Bee: gfx::drawSprite(s, assets::bee, (_g.tick() >> 1) & 1, x, y); break;
        case EntityType::Dragonfly:
            gfx::drawSprite(s, assets::dragonfly, (_g.tick() >> 1) & 1, x, y);
            break;
        case EntityType::Sparkle: {
            const int f = e.age / 3;
            if (f < assets::sparkle.frames) gfx::drawSprite(s, assets::sparkle, f, x, y);
            break;
        }
        default: break;
        }
    }

    // Mia.
    if (_g.miaVisible()) {
        spriteL(s, assets::mia, _g.miaFrame(), MIA_SCREEN_X, _g.player().top() + kWorldTopY);
    }
}

void GameScene::drawHud(IndexStrip& s) {
    gfx::fillRows(s, s.y0, s.h, kOutline);
    char buf[16];
    snprintf(buf, sizeof buf, "%lu", (unsigned long)_g.score().total());
    textL(s, 3, 5, buf, kWhite);
    for (int i = 0; i < kStartLives; ++i) {
        if (i < _g.lives()) spriteL(s, assets::heart, 0, 48 + i * 9, 4);
        else rectL(s, 50 + i * 9, 7, 4, 2, kDarkRed);   // empty heart slot
    }
    snprintf(buf, sizeof buf, "%dM", _g.score().metres());
    textL(s, 92, 5, buf, kGold);
    if (_g.state() == GameState::Playing) spriteL(s, assets::pause_icon, 0, 148, 4);
}

void GameScene::drawButton(IndexStrip& s, const Rect& r, const char* label) {
    rectL(s, r.x, r.y, r.w, r.h, kOutline);
    rectL(s, r.x + 1, r.y + 1, r.w - 2, r.h - 2, kRed);
    rectL(s, r.x + 1, r.y + r.h - 3, r.w - 2, 2, kDarkRed);   // bevel
    const int tx = r.x + (r.w - gfx::textWidth(label)) / 2;
    textShadowL(s, tx, r.y + (r.h - 6) / 2, label, kWhite, kDarkRed);
}

void GameScene::drawPanel(IndexStrip& s, int x, int y, int w, int h) {
    rectL(s, x, y, w, h, kOutline);
    rectL(s, x + 1, y + 1, w - 2, h - 2, kWhite);
    rectL(s, x + 2, y + 2, w - 4, h - 4, kOutline);
}

void GameScene::drawTitle(IndexStrip& s) {
    spriteL(s, assets::logo_berry, 0, 30, 6);
    spriteL(s, assets::logo_berry, 0, 114, 6);
    centredText(s, 6, "MIA'S", kRed, 3, kOutline);
    centredText(s, 26, "STRAWBERRY ADVENTURE", kWhite, 1, kOutline);
    char buf[24];
    snprintf(buf, sizeof buf, "BEST %lu", (unsigned long)_g.highScore());
    centredText(s, 36, buf, kGold, 1, kOutline);
    drawButton(s, kStartButton, "START");
    drawButton(s, kMuteButton, _g.muted() ? "MUTE" : "SND");
    centredText(s, 103, "TAP = JUMP", kWhite, 1, kOutline);
    centredText(s, 111, "HOLD BOTTOM-LEFT = SLIDE", kWhite, 1, kOutline);
}

void GameScene::drawSlideHint(IndexStrip& s) {
    // Faint dotted outline of the slide zone during the first run.
    const Rect& z = kSlideZone;
    for (int x = z.x; x < z.x + z.w; x += 4) {
        rectL(s, x, z.y, 1, 1, kWhite);
        rectL(s, x, z.y + z.h - 1, 1, 1, kWhite);
    }
    for (int y = z.y; y < z.y + z.h; y += 4) rectL(s, z.x + z.w - 1, y, 1, 1, kWhite);
    textShadowL(s, 22, z.y + 4, "SLIDE", kWhite, kOutline);
}

void GameScene::drawPause(IndexStrip& s) {
    drawPanel(s, 40, 34, 80, 50);
    centredText(s, 42, "PAUSED", kWhite, 2, kRed);
    drawButton(s, kResumeButton, "RESUME");
}

void GameScene::drawGameOver(IndexStrip& s) {
    drawPanel(s, 16, 20, 128, 92);
    const bool blink = (_g.tick() >> 3) & 1;
    if (_g.newHighScore()) {
        if (blink) centredText(s, 26, "NEW HIGH SCORE!", kGold, 1, kRed);
    } else {
        centredText(s, 26, "GAME OVER", kWhite, 1, kRed);
    }
    char buf[32];
    snprintf(buf, sizeof buf, "%lu", (unsigned long)_g.score().total());
    centredText(s, 36, buf, kGold, 2, kDarkRed);
    snprintf(buf, sizeof buf, "DISTANCE  %dM", _g.score().metres());
    textL(s, 30, 54, buf, kWhite);
    snprintf(buf, sizeof buf, "BERRIES   %d", _g.score().strawberries());
    textL(s, 30, 62, buf, kWhite);
    spriteL(s, assets::strawberry, 0, 112, 60);
    snprintf(buf, sizeof buf, "BEST      %lu", (unsigned long)_g.highScore());
    textL(s, 30, 72, buf, kGold);
    drawButton(s, kRetryButton, "RETRY");
    drawButton(s, kTitleButton, "TITLE");
}

}  // namespace mia
```

- [ ] **Step 14: Update `test/test_scene/test_main.cpp` for screen rows**

Change the capture buffer and the HUD assertion:

```cpp
    uint16_t bufs[2][gfx::kPanelW * gfx::kMaxStripRows];
```

```cpp
    TEST_ASSERT_EQUAL(gfx::kPanelH - gfx::kHudH, cap.rowsPushed);
```

- [ ] **Step 15: Run the gfx and scene tests**

Run: `pio test -e native -f test_gfx && pio test -e native -f test_scene`
Expected: `13 test cases: 13 succeeded`, then `2 test cases: 2 succeeded`.

- [ ] **Step 16: Compare against the reference screenshots**

```bash
for f in .pio/golden/*.ppm; do cmp "$f" ".pio/screens/$(basename "$f")" && echo "same: $(basename "$f")"; done
```

Expected: five `same:` lines and no `differ` output. If a file differs, find the first differing pixel and fix the scene before going on:

```bash
python3 -I -c "
import sys
a=open(sys.argv[1],'rb').read(); b=open(sys.argv[2],'rb').read()
h=a.index(b'\n')+1
i=next(k for k in range(h,len(a)) if a[k]!=b[k]); p=(i-h)//3
print('first difference at x', p%320, 'y', p//320)" .pio/golden/2_play_start.ppm .pio/screens/2_play_start.ppm
```

- [ ] **Step 17: Build the device firmware**

Run: `pio run -e cyd`
Expected: `SUCCESS`. This catches `src/hal/` code that uses the renderer (`lgfx_presenter.cpp` uses `kPanelBufferBytes` and `kPanelW`, both still valid).

- [ ] **Step 18: Run the full native suite in the background**

Run (background): `pio test -e native > .pio/native-tests.log 2>&1; echo "exit $?" >> .pio/native-tests.log`, then read the summary lines with `grep -E "test cases|FAILED|exit" .pio/native-tests.log`.
Expected: every suite succeeds and the last line is `exit 0`.

- [ ] **Step 19: Commit**

```bash
git add src/gfx src/game/scene.cpp tools/png2c.py assets_src/assets.json test/test_gfx/test_main.cpp test/test_scene/test_main.cpp
git commit -m "Render at native 320x240 with 8-bit strips and palette banks

Today's art is enlarged 2x at build time into bank 0, so the screens
are byte-identical to before. Gameplay stays on the 160x120 grid.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

### Task 3: Half-step scrolling

**Files:**
- Modify: `src/game/game.h`, `src/game/scene.cpp`
- Test: `test/test_game/test_main.cpp`

- [ ] **Step 1: Write the failing test**

Add to `test/test_game/test_main.cpp`, before `int main`:

```cpp
// The camera is tracked in 16.16 logical px; drawing uses one extra bit
// (screen px), so the world can scroll in half-logical-pixel steps.
void test_camera_screen_x_has_half_steps() {
    MemoryStore s;
    Game g(gameAssets(), s, fixedSeed);
    g.begin(false);
    g.startRun();
    bool sawOdd = false;
    for (int i = 0; i < 300 && g.state() == GameState::Playing; ++i) {
        g.setInvulnerable(2);
        g.update(none());
        TEST_ASSERT_EQUAL(g.cameraX(), g.cameraScreenX() >> 1);
        sawOdd |= (g.cameraScreenX() & 1) != 0;
    }
    TEST_ASSERT_TRUE(sawOdd);
}
```

and register it in `main`: `RUN_TEST(test_camera_screen_x_has_half_steps);`

- [ ] **Step 2: Run it to verify it fails**

Run: `pio test -e native -f test_game`
Expected: compile error `'class mia::Game' has no member named 'cameraScreenX'`.

- [ ] **Step 3: Add `cameraScreenX()` to `src/game/game.h`**

Below `int cameraX() const { return (int)(_camX >> 16); }` add:

```cpp
    // Camera in screen px (half logical px), for smooth scrolling.
    int cameraScreenX() const { return (int)(_camX >> 15); }
```

- [ ] **Step 4: Run the test to verify it passes**

Run: `pio test -e native -f test_game`
Expected: `18 test cases: 18 succeeded`.

- [ ] **Step 5: Use it in `src/game/scene.cpp`**

In `GameScene::drawWorld`, replace

```cpp
    const int camS = S(cam);   // camera in screen px
```

with

```cpp
    const int camS = _g.cameraScreenX();   // camera in screen px (half-step scrolling)
```

and replace the two layer calls with:

```cpp
    gfx::drawRepeatingLayer(s, assets::far_hills, S(kFarHillsY), gfx::layerScroll(camS, 2));
    gfx::drawRepeatingLayer(s, assets::mid_hedge, S(kHedgeY), gfx::layerScroll(camS, 1));
```

`cam` is no longer used in `drawWorld`; delete the line `const int cam = _g.cameraX();`.

- [ ] **Step 6: Run the scene test and look at a frame**

Run: `pio test -e native -f test_scene`
Expected: `2 test cases: 2 succeeded`. The play screenshots may now differ from `.pio/golden` by one screen pixel of scroll. That is expected.

- [ ] **Step 7: Commit**

```bash
git add src/game/game.h src/game/scene.cpp test/test_game/test_main.cpp
git commit -m "Scroll the world in half-logical-pixel steps

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

### Task 4: Measure the new renderer on the board (user)

**Files:** none changed.

- [ ] **Step 1: Ask the user to flash a build with the FPS overlay**

Ask the user to uncomment `; -DCYD_FPS_OVERLAY=1` in `platformio.ini` (under `[env:cyd]`, `build_flags`) without committing it, then run `pio run -e cyd -t upload`, play past the first hazards, and report the overlay text (format `30FPS 12.3MS LATE0`).

- [ ] **Step 2: Record the result**

Expected: `30FPS`, worst frame under 28 ms, `LATE0`. Note the measured worst frame in the Phase C commit message so later steps can compare. If it is over 28 ms already, stop and tell the user before adding more layers: the fallbacks in the spec (section 3) apply to Phase C's layers, and an over-budget Phase A means the composition loop itself needs optimising first.

---

### Task 4b: Speed up the drawing loops

**Why:** After Task 4 the slowest frame measured on the ST7789 board went from about 16 ms (160x120) to about 30-31 ms (320x240). Per-pixel `Image4::pixel()` recomputes `frame * frameBytes()` and `y * w + x`, and writes through `uint8_t*` force the compiler to reload `img.w`, `img.h` and `img.data` for every pixel.

**Changes:**
- `drawSprite`: source row pointer computed once per row, locals for width and bank, nibbles stepped directly (odd first pixel, whole bytes, odd last pixel; flipped case uses a per-pixel loop on the row pointer).
- `drawRepeatingLayer`: row pointer and locals per row, nibble taken from `row[sx >> 1]` with wrap-around.
- `expandStrip`: two pixels per 32-bit store, result byte-identical.

**Tests added (`test_gfx`):** sprite at odd x with left (x = -1) and right (x = kScreenW - 3) clipping, flipped and not; repeating layer with odd and negative scroll; `expandStrip` with 3 rows and distinct palette entries. They passed on the old code first and still pass. Reference screenshots in `.pio/golden2/` are byte-identical.

**Acceptance:** worst frame about 20 ms or less on the board, measured by the controller with the FPS overlay.

---

## Phase B: palette bank pipeline

### Task 5: Bank palettes and build checks in `png2c.py`

**Files:**
- Modify: `tools/png2c.py`, `assets_src/palettes.json`, `assets_src/assets.json`
- Create: `tools/test_png2c.py`

- [ ] **Step 1: Write the failing tool tests in `tools/test_png2c.py`**

```python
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

    def test_rejects_duplicate_bank(self):
        self.png("a.png", 2, 1)
        self.errors([{"name": "a", "file": "sprites/a.png", "frame_w": 2, "frame_h": 1}],
                    palettes([bank(0, all=GARDEN), bank(0, all=GARDEN)]), "defined twice")


if __name__ == "__main__":
    unittest.main()
```

- [ ] **Step 2: Run them to verify they fail**

Run: `python3 -m unittest discover -s tools -p "test_*.py" -v`
Expected: errors `module 'png2c' has no attribute 'build'`.

- [ ] **Step 3: Replace `tools/png2c.py`**

```python
#!/usr/bin/env python3
"""Converts indexed PNGs + bank palettes into C++ data for the game.

    python3 tools/png2c.py            # writes src/assets/assets.{h,cpp}

Inputs:  assets_src/assets.json (image list), assets_src/palettes.json (banks)
Rules:   images are palette ('P') PNGs using indices 0..15 only (0 is
         transparent); each frame's width must be even; the sheet must be a
         whole number of frames. Each image names a palette bank (0-15,
         default 0) and may be enlarged at build time with "scale".
         palettes.json lists banks; each bank gives 16 colours either for
         every setting ("all") or per setting ("settings").
"""
import json
import os
import sys

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "assets_src")
OUT = os.path.join(ROOT, "src", "assets")
BANK_SIZE = 16
BANK_COUNT = 16


class AssetError(Exception):
    pass


def rgb565(hexstr):
    r, g, b = int(hexstr[1:3], 16), int(hexstr[3:5], 16), int(hexstr[5:7], 16)
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def load_image(src, entry):
    path = os.path.join(src, entry["file"])
    img = Image.open(path)
    if img.mode != "P":
        raise AssetError(f"{entry['file']}: must be an indexed (palette) PNG, got mode {img.mode}")
    scale = entry.get("scale", 1)
    if scale != 1:
        img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
    fw, fh = entry["frame_w"] * scale, entry["frame_h"] * scale
    if fw % 2:
        raise AssetError(f"{entry['file']}: frame width {fw} must be even")
    if img.height != fh:
        raise AssetError(f"{entry['file']}: height {img.height} != frame_h {fh}")
    if img.width % fw:
        raise AssetError(f"{entry['file']}: width {img.width} is not a multiple of frame_w {fw}")
    frames = img.width // fw
    if frames > 255:
        raise AssetError(f"{entry['file']}: too many frames ({frames})")
    px = img.load()
    data = bytearray()
    for f in range(frames):
        nib = []
        for y in range(fh):
            for x in range(fw):
                v = px[f * fw + x, y]
                if v > 15:
                    raise AssetError(
                        f"{entry['file']}: pixel ({f * fw + x},{y}) uses palette index {v}; only 0-15 allowed")
                nib.append(v)
        for i in range(0, len(nib), 2):
            data.append((nib[i] << 4) | nib[i + 1])
    return fw, fh, frames, data


def bank_palettes(pals):
    """Returns {setting: [256 hex colours]} and the set of defined banks."""
    order = pals["order"]
    full = {s: ["#000000"] * (BANK_SIZE * BANK_COUNT) for s in order}
    defined = set()
    for b in pals["banks"]:
        n = b["bank"]
        if not 0 <= n < BANK_COUNT:
            raise AssetError(f"bank {n}: must be 0-{BANK_COUNT - 1}")
        if n in defined:
            raise AssetError(f"bank {n} is defined twice in palettes.json")
        defined.add(n)
        for s in order:
            if "all" in b:
                cols = b["all"]
            elif s in b.get("settings", {}):
                cols = b["settings"][s]
            else:
                raise AssetError(f"bank {n} ({b.get('name', '')}): no colours for setting '{s}'")
            if len(cols) != BANK_SIZE:
                raise AssetError(f"bank {n} ({b.get('name', '')}), setting '{s}': needs 16 colours, has {len(cols)}")
            full[s][n * BANK_SIZE:(n + 1) * BANK_SIZE] = cols
    return full, defined


def build(src, out):
    with open(os.path.join(src, "assets.json")) as f:
        manifest = json.load(f)
    with open(os.path.join(src, "palettes.json")) as f:
        pals = json.load(f)
    full, defined = bank_palettes(pals)
    order = pals["order"]

    os.makedirs(out, exist_ok=True)
    h = ["// GENERATED by tools/png2c.py - do not edit.", "#pragma once",
         '#include "gfx/image.h"', '#include "gfx/palette.h"', "", "namespace assets {", ""]
    c = ["// GENERATED by tools/png2c.py - do not edit.", '#include "assets.h"', "",
         "namespace assets {", ""]

    total = 0
    for e in manifest["images"]:
        bank = e.get("bank", 0)
        if bank not in defined:
            raise AssetError(f"{e['file']}: uses bank {bank}, which palettes.json doesn't define")
        w, hh, n, data = load_image(src, e)
        total += len(data)
        name = e["name"]
        h.append(f"extern const gfx::Image4 {name};   // {n} x {w}x{hh}, bank {bank}")
        c.append(f"static const uint8_t {name}_data[{len(data)}] = {{")
        for i in range(0, len(data), 24):
            c.append("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 24]) + ",")
        c.append("};")
        c.append(f"const gfx::Image4 {name} = {{{w}, {hh}, {n}, {bank}, {name}_data}};")
        c.append("")

    h += ["", f"constexpr int kSettingCount = {len(order)};"]
    h.append("enum Setting : uint8_t { " + ", ".join(f"kSetting_{s}" for s in order) + " };")
    h.append("extern const gfx::Palette kSettingPalettes[kSettingCount];   // 16 banks x 16 colours")
    h.append("extern const char* const kSettingNames[kSettingCount];")
    c.append("const gfx::Palette kSettingPalettes[kSettingCount] = {")
    for s in order:
        c.append(f"    {{{{{', '.join(f'0x{rgb565(x):04x}' for x in full[s])}}}}},   // {s}")
    c.append("};")
    c.append("const char* const kSettingNames[kSettingCount] = {" +
             ", ".join(f'"{s.upper()}"' for s in order) + "};")
    h += ["", "}  // namespace assets", ""]
    c += ["", "}  // namespace assets", ""]

    for fname, lines in (("assets.h", h), ("assets.cpp", c)):
        path = os.path.join(out, fname)
        text = "\n".join(lines)
        if not os.path.exists(path) or open(path).read() != text:
            with open(path, "w") as f:
                f.write(text)
    return len(manifest["images"]), total, len(order)


def main():
    n, total, settings = build(SRC, OUT)
    print(f"png2c: {n} images, {total} bytes, {settings} palettes")


if __name__ == "__main__":
    try:
        main()
    except AssetError as e:
        print(f"png2c: ERROR: {e}", file=sys.stderr)
        sys.exit(1)
```

- [ ] **Step 4: Run the tool tests to verify they pass**

Run: `python3 -m unittest discover -s tools -p "test_*.py" -v`
Expected: `Ran 10 tests` and `OK`.

- [ ] **Step 5: Convert `assets_src/palettes.json` to the bank format**

Bank 0 holds today's 16 colours per setting (indices 0-11 from each setting, 12-15 from `mia`), so the game still looks the same:

```json
{
  "_comment": "Palette banks: bank*16 + colour is the strip index. Each bank has 16 colours, either the same in every setting ('all') or per setting ('settings'). Colour 0 is transparent in images. See assets_src/README.md.",
  "order": ["garden", "field", "greenhouse", "sunset"],
  "banks": [
    {"bank": 0, "name": "ui", "settings": {
      "garden":     ["#7ec8ff", "#c8ecff", "#9bd3a0", "#6fb38a", "#1e6b3a", "#3fa34d", "#8b5a2b", "#5a3820", "#e8283c", "#9e1530", "#ffd23c", "#fff8f0", "#7a4a26", "#ffd2b0", "#ff7fae", "#1a1020"],
      "field":      ["#9fd8ff", "#ffe9d6", "#e89aa8", "#c46a7e", "#2b7a2b", "#56b847", "#a0653a", "#6b4226", "#e8283c", "#9e1530", "#ffd23c", "#fff8f0", "#7a4a26", "#ffd2b0", "#ff7fae", "#1a1020"],
      "greenhouse": ["#cfe9d8", "#f2fff6", "#a7c4b5", "#7d9c8c", "#1f5e45", "#4caf6a", "#c0693f", "#7d3f24", "#e8283c", "#9e1530", "#ffd23c", "#ffffff", "#7a4a26", "#ffd2b0", "#ff7fae", "#1a1020"],
      "sunset":     ["#ff9a5c", "#ffd38a", "#7a3f6b", "#4f2650", "#24443a", "#3d6e4a", "#6e4430", "#43281f", "#ff3b4a", "#a0183a", "#ffe066", "#fff0e0", "#7a4a26", "#ffd2b0", "#ff7fae", "#1a1020"]
    }}
  ]
}
```

- [ ] **Step 6: Give every image an explicit bank in `assets_src/assets.json`**

Add `"bank": 0` to all 19 entries (next to `"scale": 2`), and update the `_comment` to: `"Images converted to src/assets/assets.{h,cpp} by tools/png2c.py. frame_w/frame_h describe the PNG; 'scale' enlarges it at build time; 'bank' picks its palette bank in palettes.json."`

- [ ] **Step 7: Point the old art generator at bank 0**

`tools/make_placeholder_art.py` reads the old format in `palette_bytes()`. Replace that function with:

```python
def palette_bytes():
    with open(os.path.join(SRC, "palettes.json")) as f:
        pal = json.load(f)
    bank0 = next(b for b in pal["banks"] if b["bank"] == 0)
    colours = bank0["all"] if "all" in bank0 else bank0["settings"]["garden"]
    out = []
    for c in colours:
        out += [int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16)]
    return out + [0] * (768 - len(out))
```

- [ ] **Step 8: Rebuild the assets and confirm the screens are unchanged**

```bash
python3 tools/png2c.py && pio test -e native -f test_scene && pio test -e native -f test_gfx
```

Expected: `png2c: 19 images, ... bytes, 4 palettes`, then both suites pass. The generated palette for bank 0 equals the old 16-colour palette, so the title screenshot matches `.pio/golden/1_title.ppm` (the title camera is at 0, so half-step scrolling doesn't affect it):

```bash
cmp .pio/golden/1_title.ppm .pio/screens/1_title.ppm && echo same
```

Expected: `same`.

- [ ] **Step 9: Commit**

```bash
git add tools/png2c.py tools/test_png2c.py tools/make_placeholder_art.py assets_src/palettes.json assets_src/assets.json
git commit -m "Palette banks in png2c with build checks and tests

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

(`src/assets/` is generated at build time and is not tracked, apart from `.gitkeep`.)

---

## Phase C: backgrounds and ground

### Task 6: Shared art helpers

**Files:**
- Create: `tools/art/__init__.py`, `tools/art/common.py`

- [ ] **Step 1: Create `tools/art/__init__.py`**

```python
"""Art generators for Mia's Strawberry Adventure (see tools/make_placeholder_art.py)."""
```

- [ ] **Step 2: Create `tools/art/common.py`**

```python
"""Shared helpers for the art generators: palettes, grids, dithering, saving."""
import json
import os

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "assets_src")

BAYER = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]


def dith(x, y, t):
    """Ordered dither: True on roughly fraction t (0..1) of pixels."""
    return t * 16 > BAYER[y & 3][x & 3] + 0.5


def blank(w, h):
    return [[0] * w for _ in range(h)]


def grid(text, legend, w, h):
    """Parses an ASCII drawing. `legend` maps characters to colour indices."""
    rows = [r.strip() for r in text.strip("\n").split("\n")]
    if len(rows) != h:
        raise ValueError(f"expected {h} rows, got {len(rows)}")
    out = []
    for y, r in enumerate(rows):
        if len(r) != w:
            raise ValueError(f"row {y}: expected {w} columns, got {len(r)}: {r!r}")
        out.append([legend[ch] for ch in r])
    return out


def paste(dst, src, ox=0, oy=0):
    """Copies non-zero pixels of src onto dst at (ox, oy), clipped."""
    for y, row in enumerate(src):
        for x, v in enumerate(row):
            if v and 0 <= oy + y < len(dst) and 0 <= ox + x < len(dst[0]):
                dst[oy + y][ox + x] = v


def flip(g):
    return [list(reversed(r)) for r in g]


def bank_colours(bank, setting="garden"):
    """The 16 hex colours of a bank for a setting, from palettes.json."""
    with open(os.path.join(SRC, "palettes.json")) as f:
        pal = json.load(f)
    b = next(b for b in pal["banks"] if b["bank"] == bank)
    return b["all"] if "all" in b else b["settings"][setting]


def save(name, frames, subdir, bank):
    """Saves frames (2D index grids, all the same size) side by side as an
    indexed PNG whose embedded palette is the bank's garden colours."""
    h, w = len(frames[0]), len(frames[0][0])
    img = Image.new("P", (w * len(frames), h), 0)
    pal = []
    for c in bank_colours(bank):
        pal += [int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16)]
    img.putpalette(pal + [0] * (768 - len(pal)))
    px = img.load()
    for i, g in enumerate(frames):
        assert len(g) == h and all(len(r) == w for r in g), name
        for y in range(h):
            for x in range(w):
                assert 0 <= g[y][x] <= 15, f"{name}: colour {g[y][x]} at ({x},{y})"
                px[i * w + x, y] = g[y][x]
    path = os.path.join(SRC, subdir, name + ".png")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path, transparency=0)
    return path, w, h, len(frames)
```

- [ ] **Step 3: Check that it imports**

Run: `python3 -c "import sys; sys.path.insert(0,'tools'); from art import common; print(common.bank_colours(0)[:2])"`
Expected: `['#7ec8ff', '#c8ecff']`.

- [ ] **Step 4: Commit**

```bash
git add tools/art/__init__.py tools/art/common.py
git commit -m "Add shared helpers for the art generators

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

### Task 7: Background palettes and generators

**Files:**
- Modify: `assets_src/palettes.json`
- Create: `tools/art/backgrounds.py`

- [ ] **Step 1: Add banks 6–11 to `assets_src/palettes.json`**

Append these six entries to the `banks` array, after bank 0. Colour order per bank: sky 1–8 top → horizon; clouds 1–4 light → shadow; hills 1 rim, 2 light, 3 mid, 4 shade; hedge 1–5 dark → light; tiles 1–4 grass dark → light, 5–9 soil light → dark, 10–12 pebble light → dark, 13–15 platform wood light → dark.

```json
    {"bank": 6, "name": "sky", "settings": {
      "garden": ["#000000", "#4aa3ef", "#61aff1", "#78bbf3", "#8fc7f5", "#a7d3f7", "#bedff9", "#d5ebfb", "#ecf7fd", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "field": ["#000000", "#6fb8f0", "#84c0ed", "#98c7eb", "#adcfe8", "#c1d7e5", "#d6dfe2", "#eae6e0", "#ffeedd", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "greenhouse": ["#000000", "#9fd6c4", "#abdccb", "#b7e2d3", "#c3e8da", "#d0ede2", "#dcf3e9", "#e8f9f1", "#f4fff8", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "sunset": ["#000000", "#e8706a", "#eb7f6f", "#ef8e75", "#f29d7a", "#f5ab80", "#f8ba85", "#fcc98b", "#ffd890", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"]
    }},
    {"bank": 7, "name": "clouds", "settings": {
      "garden": ["#000000", "#ffffff", "#eef6fb", "#cfe2ee", "#b3cfe0", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "field": ["#000000", "#fffaf4", "#fdeee6", "#efd2cc", "#dcb4b4", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "greenhouse": ["#000000", "#ffffff", "#f0fbf6", "#d2eade", "#b6d6c6", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "sunset": ["#000000", "#fff2d8", "#ffd8b0", "#f0a890", "#c87a80", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"]
    }},
    {"bank": 8, "name": "far_hills", "settings": {
      "garden": ["#000000", "#d6efd0", "#a9dba5", "#8cc792", "#76b483", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "field": ["#000000", "#ffd6dc", "#f0aab6", "#e08c9e", "#c46a7e", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "greenhouse": ["#000000", "#e2f2ea", "#bcd8c9", "#a2c2b2", "#7d9c8c", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "sunset": ["#000000", "#c070a0", "#9a5088", "#7a3f6b", "#5a2c58", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"]
    }},
    {"bank": 9, "name": "near_hills", "settings": {
      "garden": ["#000000", "#b9e3a6", "#7fc47a", "#62ad68", "#4b9658", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "field": ["#000000", "#f6b8c0", "#d88498", "#c06a82", "#a0506a", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "greenhouse": ["#000000", "#c6e2cf", "#94bba3", "#78a38a", "#5e8a72", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "sunset": ["#000000", "#8a4a78", "#6a3466", "#4f2650", "#3a1a40", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"]
    }},
    {"bank": 10, "name": "hedge", "settings": {
      "garden": ["#000000", "#1c5c33", "#277a3f", "#38974b", "#56b45a", "#8fd673", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "field": ["#000000", "#215f22", "#2b7a2b", "#3f9a38", "#56b847", "#8ed86a", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "greenhouse": ["#000000", "#174d39", "#1f5e45", "#2f8458", "#4caf6a", "#86d494", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"],
      "sunset": ["#000000", "#18302a", "#24443a", "#30584a", "#3d6e4a", "#5e9060", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000"]
    }},
    {"bank": 11, "name": "tiles", "settings": {
      "garden": ["#000000", "#2f8a3e", "#43a84a", "#6cc755", "#a4e27a", "#9a6434", "#87552a", "#744822", "#5f3a1c", "#4a2d16", "#c9b79c", "#9c8a70", "#6e5e4a", "#d9a066", "#a8743e", "#6e4a26"],
      "field": ["#000000", "#2b7a2b", "#43a040", "#62bd52", "#9ade76", "#b0703f", "#a0653a", "#8a5530", "#6b4226", "#52321c", "#d8c0a4", "#a89076", "#76624e", "#e0aa70", "#b07c46", "#74502c"],
      "greenhouse": ["#000000", "#1f6a48", "#33905a", "#4caf6a", "#88d494", "#d07a4a", "#c0693f", "#a25634", "#7d3f24", "#5e2e1a", "#d4cfc4", "#a8a296", "#7a7468", "#e8e0d0", "#b8b0a0", "#807868"],
      "sunset": ["#000000", "#24443a", "#30604a", "#3d7a52", "#6a9a62", "#7e5038", "#6e4430", "#5a3628", "#43281f", "#301c16", "#b09080", "#806858", "#58463c", "#c08a5a", "#905e3a", "#5e3c24"]
    }}
```

Put a comma after bank 0's closing `}` so the array stays valid JSON.

- [ ] **Step 2: Create `tools/art/backgrounds.py`**

Every layer tiles seamlessly across its width: waves use whole numbers of cycles per 320 px, and features are placed modulo the width.

```python
"""Backgrounds and ground at screen resolution (bank-indexed, 16 colours each).

Layer sizes match docs/superpowers/specs/2026-12-11-detailed-art-design.md.
Every layer repeats horizontally without a seam.
"""
import math
import random

from .common import blank, dith

W = 320


def sky():
    """16 x 208 vertical gradient, colours 1 (top) .. 8 (horizon), dithered."""
    h = 208
    g = blank(16, h)
    for y in range(h):
        f = y / (h - 1) * 7
        b, t = int(f), f - int(f)
        for x in range(16):
            g[y][x] = 1 + min(7, b + (1 if dith(x, y, t) else 0))
    return g


def _puff(g, cx, cy, r):
    h = len(g)
    for y in range(-r, r + 1):
        for x in range(-r, r + 1):
            q = (x * x + y * y) / (r * r)
            if q > 1 or not 0 <= cy + y < h:
                continue
            shade = (y + r * 0.6) / (r * 1.8) + q * 0.3
            k = max(0, min(3, int(shade * 3.2)))
            g[cy + y][(cx + x) % W] = 1 + k


def clouds():
    """320 x 64, transparent background, three shaded clouds."""
    g = blank(W, 64)
    for cx, cy in ((48, 30), (168, 22), (262, 38)):
        for dx, dy, r in ((-14, 4, 10), (0, 0, 14), (14, 4, 10), (26, 6, 8)):
            _puff(g, cx + dx, cy + dy, r)
    return g


def _hills(h, base, amp, c1, c2, phase):
    g = blank(W, h)
    for x in range(W):
        a = 2 * math.pi * x / W
        top = base - amp * (0.6 * math.sin(c1 * a + phase) + 0.4 * math.sin(c2 * a + phase * 0.3))
        slope = math.cos(c1 * a + phase)
        for y in range(max(0, int(top)), h):
            depth = (y - top) / 28
            k = 0 if depth < 0.08 else 1 if depth < 0.5 else 2 if depth < 1.2 else 3
            if k == 2 and dith(x, y, (depth - 0.5) / 0.7 * 0.6):
                k = 3
            if k == 1 and slope > 0.5 and dith(x, y, 0.5):
                k = 2
            g[y][x] = 1 + k
    return g


def far_hills():
    return _hills(80, base=40, amp=18, c1=2, c2=5, phase=1.3)


def near_hills():
    return _hills(64, base=30, amp=14, c1=3, c2=7, phase=0.4)


def hedge():
    """320 x 48: a row of rounded bushes lit from the top left, solid at the base."""
    g = blank(W, 48)
    n = 13
    for i in range(n):
        cx = round(i * W / n)
        r = 16 + ((i * 7) % 4) * 2
        cy = 30 + (i % 3) * 4
        for y in range(-r, r + 1):
            for x in range(-r, r + 1):
                if (x * x + y * y) / (r * r) > 1 or not 0 <= cy + y < 48:
                    continue
                lit = 1 - ((x + r * 0.5) ** 2 + (y + r * 0.6) ** 2) / (r * r * 2.2)
                k = int(lit * 4 + (0.4 if dith(cx + x, cy + y, 0.5) else 0))
                if (x * 3 + y * 5 + i) % 11 == 0:
                    k += 1   # leaf flecks
                g[cy + y][(cx + x) % W] = 1 + max(0, min(4, k))
    for y in range(40, 48):
        for x in range(W):
            if g[y][x] == 0:
                g[y][x] = 1
    return g


# ---- ground tiles: 10 frames of 32x32 (frame N = tile id N) ----------------
GRASS = (1, 2, 3, 4)          # dark .. light
SOIL = (5, 6, 7, 8, 9)        # light .. dark
PEBBLE = (10, 11, 12)         # light .. dark
WOOD = (13, 14, 15)           # light .. dark


def _soil(g, y0, seed):
    rnd = random.Random(seed)
    for y in range(y0, 32):
        for x in range(32):
            n = (x * 7 + y * 13 + (x * y) % 5) % 9
            g[y][x] = SOIL[1] if n < 4 else SOIL[2] if n < 7 else SOIL[3]
            if dith(x, y, 0.15):
                g[y][x] = SOIL[0]
    for _ in range(3):   # pebbles away from the tile edges, so tiles join cleanly
        px, py = rnd.randint(5, 26), rnd.randint(y0 + 4, 27)
        for yy in range(-2, 3):
            for xx in range(-3, 4):
                if (xx * xx) / 9 + (yy * yy) / 4 <= 1:
                    g[py + yy][px + xx] = PEBBLE[0] if yy < -0.5 else PEBBLE[1] if yy < 1 else PEBBLE[2]


def _grass_top(g):
    """Grass from the tile's top row (the physics surface) down to row 13."""
    for x in range(32):
        notch = (x * 5 + 3) % 7 < 2          # small gaps along the top edge
        for y in range(0, 14):
            if y == 0 and notch:
                continue
            k = 3 if y < 2 else 2 if y < 5 else 1 if y < 10 else 0
            if k == 2 and (x * 3 + y) % 7 == 0:
                k = 3                          # blade highlights
            if k == 1 and dith(x, y, 0.35):
                k = 0
            g[y][x] = GRASS[k]


def _cut_corner(g, left, rows):
    """Rounds the top corner of an edge tile and darkens the edge column."""
    for y in range(rows):
        for x in range(4 - min(4, y)):
            g[y][x if left else 31 - x] = 0
    for y in range(4, 32):
        g[y][0 if left else 31] = SOIL[4] if y >= 14 else GRASS[0]


def _platform(g, left_end=False, right_end=False):
    for y in range(0, 12):
        for x in range(32):
            k = 0 if y < 2 else 1 if y < 9 else 2
            if y in (5,) and x % 16 == 7:
                k = 2                      # plank joint
            g[y][x] = WOOD[k]
    if left_end or right_end:
        for y in range(12):
            for x in range(3):
                if y < 3 - x or y > 8 + x:
                    g[y][x if left_end else 31 - x] = 0


def tiles():
    frames = [blank(32, 32) for _ in range(10)]
    # 1 grass top, 4/5 grass top left/right edge
    for i in (1, 4, 5):
        _soil(frames[i], 14, seed=i)
        _grass_top(frames[i])
    _cut_corner(frames[4], True, 6)
    _cut_corner(frames[5], False, 6)
    # 2 soil, 8/9 soil left/right edge
    for i in (2, 8, 9):
        _soil(frames[i], 0, seed=i)
    for y in range(32):
        frames[8][y][0] = SOIL[4]
        frames[9][y][31] = SOIL[4]
    # 3 platform, 6/7 platform ends
    _platform(frames[3])
    _platform(frames[6], left_end=True)
    _platform(frames[7], right_end=True)
    return frames
```

- [ ] **Step 3: Generate the background PNGs**

Add the new generators to `tools/make_placeholder_art.py`. At the top, after `from PIL import Image`, add:

```python
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art import backgrounds, common  # noqa: E402
```

In `main()`, add a second job table for bank-tagged art and run it after the old one (the old `far_hills`, `mid_hedge` and `tiles` entries are removed from the old table):

```python
    banked = {
        # name: (make, subdir, bank)
        "sky":        (lambda: [backgrounds.sky()], "tiles", 6),
        "clouds":     (lambda: [backgrounds.clouds()], "tiles", 7),
        "far_hills":  (lambda: [backgrounds.far_hills()], "tiles", 8),
        "near_hills": (lambda: [backgrounds.near_hills()], "tiles", 9),
        "hedge":      (lambda: [backgrounds.hedge()], "tiles", 10),
        "tiles":      (lambda: backgrounds.tiles(), "tiles", 11),
    }
    for name, (make, sub, bank) in banked.items():
        if args.only and name not in args.only:
            continue
        path, w, h, n = common.save(name, make(), sub, bank)
        print(f"{os.path.relpath(path, ROOT)}: {n} x {w}x{h} (bank {bank})")
```

Then run: `python3 tools/make_placeholder_art.py --only sky clouds far_hills near_hills hedge tiles && git rm -q assets_src/tiles/mid_hedge.png`
Expected: six lines such as `assets_src/tiles/sky.png: 1 x 16x208 (bank 6)` and `assets_src/tiles/tiles.png: 10 x 32x32 (bank 11)`.

- [ ] **Step 4: Register the layers in `assets_src/assets.json`**

Replace the `tiles`, `far_hills` and `mid_hedge` entries with:

```json
    {"name": "tiles",       "file": "tiles/tiles.png",        "frame_w": 32,  "frame_h": 32,  "bank": 11},
    {"name": "sky",         "file": "tiles/sky.png",          "frame_w": 16,  "frame_h": 208, "bank": 6},
    {"name": "clouds",      "file": "tiles/clouds.png",       "frame_w": 320, "frame_h": 64,  "bank": 7},
    {"name": "far_hills",   "file": "tiles/far_hills.png",    "frame_w": 320, "frame_h": 80,  "bank": 8},
    {"name": "near_hills",  "file": "tiles/near_hills.png",   "frame_w": 320, "frame_h": 64,  "bank": 9},
    {"name": "hedge",       "file": "tiles/hedge.png",        "frame_w": 320, "frame_h": 48,  "bank": 10}
```

(No `scale`: these are drawn at screen resolution.)

- [ ] **Step 5: Run png2c**

Run: `python3 tools/png2c.py`
Expected: `png2c: 22 images, ... bytes, 4 palettes` and no error.

### Task 8: Draw the five layers and add per-setting screenshots

**Files:**
- Modify: `src/game/scene.cpp`, `src/game/game.h`, `src/game/game.cpp`
- Test: `test/test_scene/test_main.cpp`

- [ ] **Step 1: Add the per-setting screenshot test (failing)**

Add to `test/test_scene/test_main.cpp`, before `int main`:

```cpp
// One play screenshot per setting, for reviewing backgrounds without the board.
void test_render_each_setting() {
    static const char* const kNames[] = {"6_setting_garden", "7_setting_field",
                                         "8_setting_greenhouse", "9_setting_sunset"};
    for (int st = 0; st < assets::kSettingCount; ++st) {
        MemoryStore store;
        Game g(ga(), store, seed);
        GameScene sc(g);
        gfx::Renderer r(cap);
        g.begin(false);
        g.startRun();
        for (int i = 0; i < 90; ++i) { g.setInvulnerable(2); g.update(InputFrame{}); }
        g.debugSetSetting(st);
        shot(r, sc, kNames[st]);
        TEST_ASSERT_EQUAL_MEMORY(assets::kSettingPalettes[st].c, g.palette().c, sizeof(gfx::Palette));
    }
}
```

Register it: `RUN_TEST(test_render_each_setting);`

- [ ] **Step 2: Run it to verify it fails**

Run: `pio test -e native -f test_scene`
Expected: compile error `'class mia::Game' has no member named 'debugSetSetting'` (and `mid_hedge` is no longer an asset).

- [ ] **Step 3: Add the test hook to `src/game/game.h` and `src/game/game.cpp`**

In `game.h`, under `// Testing hooks.`, add:

```cpp
    // Jumps straight to a setting's palette (screenshots only).
    void debugSetSetting(int s);
```

In `game.cpp`, after `Game::startRun()`'s definition, add:

```cpp
void Game::debugSetSetting(int s) {
    _setting = s;
    _fader.set(_a.settingPalettes[s]);
}
```

- [ ] **Step 4: Draw the layers in `src/game/scene.cpp`**

Replace the constants `kSky`, `kHorizon`, `kFarHillsY`, `kHedgeY` and the sky loop plus the two `drawRepeatingLayer` calls. New constants in the anonymous namespace (screen px):

```cpp
// Background layers (screen px): y position and parallax shift.
constexpr int kCloudsY = gfx::kPlayfieldY + 8, kCloudsShift = 4;
constexpr int kFarHillsY = 88, kFarHillsShift = 3;
constexpr int kNearHillsY = 112, kNearHillsShift = 2;
constexpr int kHedgeY = 140, kHedgeShift = 1;
constexpr uint8_t kSkyTop = gfx::bankIndex(6, 1);
```

Change the bank-0 constant line to:

```cpp
constexpr uint8_t kRed = 8, kDarkRed = 9, kGold = 10, kWhite = 11, kOutline = 15;
```

In `drawWorld`, replace everything from the `// Sky:` comment to the second `drawRepeatingLayer` call with:

```cpp
    // Back to front: sky, clouds, far hills, near hills, hedge.
    if (s.y0 < gfx::kPlayfieldY) gfx::fillRect(s, 0, 0, gfx::kScreenW, gfx::kPlayfieldY, kSkyTop);   // title only
    gfx::drawRepeatingLayer(s, assets::sky, gfx::kPlayfieldY, 0);
    gfx::drawRepeatingLayer(s, assets::clouds, kCloudsY, gfx::layerScroll(camS, kCloudsShift));
    gfx::drawRepeatingLayer(s, assets::far_hills, kFarHillsY, gfx::layerScroll(camS, kFarHillsShift));
    gfx::drawRepeatingLayer(s, assets::near_hills, kNearHillsY, gfx::layerScroll(camS, kNearHillsShift));
    gfx::drawRepeatingLayer(s, assets::hedge, kHedgeY, gfx::layerScroll(camS, kHedgeShift));
```

Remove `#include <string.h>` if nothing else uses `memset`.

- [ ] **Step 5: Run the scene test**

Run: `pio test -e native -f test_scene`
Expected: `3 test cases: 3 succeeded`.

- [ ] **Step 6: Convert the screenshots and review them**

```bash
mkdir -p .pio/screens_png && for f in .pio/screens/*.ppm; do sips -s format png "$f" --out ".pio/screens_png/$(basename "${f%.ppm}").png" >/dev/null 2>&1 || python3 -I -c "
import sys,zlib,struct
d=open(sys.argv[1],'rb').read(); hdr,px=d.split(b'\n',1); _,w,h,_=hdr.split(); w,h=int(w),int(h)
c=lambda t,x: struct.pack('>I',len(x))+t+x+struct.pack('>I',zlib.crc32(t+x)&0xffffffff)
raw=b''.join(b'\0'+px[y*w*3:(y+1)*w*3] for y in range(h))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+c(b'IDAT',zlib.compress(raw))+c(b'IEND',b''))" "$f" ".pio/screens_png/$(basename "${f%.ppm}").png"; done; ls .pio/screens_png
```

Open `.pio/screens_png/6_setting_garden.png` through `9_setting_sunset.png` with the Read tool. Check:
- the sky is a smooth dithered gradient with no hard seam at row 32
- clouds, both hill ranges and the hedge appear in that order, back to front
- no visible seam where a layer repeats (look across x = 0 and the wrap point)
- the ground tiles join without gaps, and the grass starts at the tile's top row so Mia's feet touch it
- the four settings are clearly different and readable, with Mia and the HUD still on top

Adjust colours in `palettes.json` or shapes in `backgrounds.py`, regenerate, and repeat until all five checks pass. Show the four setting screenshots to the user before committing.

- [ ] **Step 7: Check the firmware size**

Run: `pio run -e cyd | grep -E "Flash:|RAM:"`
Expected: Flash usage under 60 % of the app partition, RAM roughly as before (the index strip grew by 7.7 KB; palettes are in flash).

- [ ] **Step 8: Run the full native suite in the background**

Run (background): `pio test -e native > .pio/native-tests.log 2>&1; echo "exit $?" >> .pio/native-tests.log`, then `grep -E "test cases|FAILED|exit" .pio/native-tests.log`.
Expected: every suite succeeds and the last line is `exit 0`.

- [ ] **Step 9: Commit**

```bash
git add tools/art/backgrounds.py tools/make_placeholder_art.py assets_src/palettes.json assets_src/assets.json assets_src/tiles src/game/scene.cpp src/game/game.h src/game/game.cpp test/test_scene/test_main.cpp
git commit -m "Detailed backgrounds: sky, clouds, two hill ranges, hedge and ground

Five parallax layers and 32x32 ground tiles in banks 6-11, recoloured
for all four settings.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

## Phase D: characters and objects

The pixel content in this phase is hand-authored art. Each task fixes the canvas, palette, frame list and constraints; the grids themselves are drawn while executing the task and are accepted by the review step (screenshots shown to the user), not by a byte-exact expected output.

### Task 9: Object and Mia palettes

**Files:**
- Modify: `assets_src/palettes.json`

- [ ] **Step 1: Add banks 1–5**

Append to the `banks` array. These banks use `all`, so objects and Mia look the same in every setting.

```json
    {"bank": 1, "name": "mia", "all": ["#000000", "#b07a48", "#7a4a26", "#4e2c16", "#ffe4cc", "#ffd2b0", "#e0a07c", "#ffc2da", "#ff8ab6", "#e0609a", "#a83a72", "#5a2a3a", "#2a1a30", "#ffffff", "#ff9a9a", "#1a1020"]},
    {"bank": 2, "name": "pickups", "all": ["#000000", "#ff9a9a", "#ff4a5a", "#e8283c", "#b81c34", "#7e1028", "#ffe9a8", "#1e6b3a", "#3fa34d", "#74c95b", "#fff2a0", "#ffd23c", "#c89a10", "#ffffff", "#8b5a2b", "#1a1020"]},
    {"bank": 3, "name": "ground_hazards", "all": ["#000000", "#c8d870", "#98b048", "#687a30", "#c08a50", "#8a5a30", "#b8e4ff", "#6ab4e8", "#3a78b8", "#8a4a7a", "#5a2a50", "#d8c0d0", "#e83a3a", "#8a1a2a", "#ffffff", "#1a1020"]},
    {"bank": 4, "name": "flying_hazards", "all": ["#000000", "#8ac8f0", "#4a90d0", "#2a5a98", "#ffa030", "#ffd84a", "#d8a010", "#2a2030", "#ffffff", "#c8e8ff", "#4ad0b0", "#2a9a80", "#1a6050", "#f0f0f0", "#e83a3a", "#1a1020"]},
    {"bank": 5, "name": "vine", "all": ["#000000", "#1c5228", "#2c7438", "#43954a", "#66b45a", "#98d470", "#c8ec96", "#ff8ab6", "#ffd23c", "#000000", "#000000", "#000000", "#000000", "#000000", "#000000", "#1a1020"]},
```

Colour roles, used by the grids in Tasks 10 and 11:

| Bank | Colours |
|---|---|
| 1 Mia | 1–3 hair light/mid/dark, 4–6 skin light/mid/shade, 7–10 dress light/mid/dark/deep, 11 shoes, 12 eyes, 13 eye highlight, 14 blush, 15 outline |
| 2 pickups | 1–5 berry light → deep, 6 seed fleck, 7–9 leaf dark/mid/light, 10–12 gold light/mid/dark, 13 sparkle white, 14 seed pickup brown, 15 outline |
| 3 ground hazards | 1–3 slug body light/mid/dark, 4–5 slug shell light/dark, 6–8 puddle light/mid/dark, 9–10 bramble stem/dark, 11 thorn tip, 12–13 beetle shell red/dark, 14 highlight, 15 outline |
| 4 flying hazards | 1–3 bird light/mid/dark, 4 beak orange, 5–6 bee yellow/dark yellow, 7 bee stripe, 8 wing white, 9 wing tint, 10–12 dragonfly light/mid/dark, 13 eye white, 14 eye red, 15 outline |
| 5 vine | 1–6 green dark → light, 7 flower pink, 8 flower centre, 15 outline |

- [ ] **Step 2: Check the palettes still build**

Run: `python3 tools/png2c.py`
Expected: `png2c: 22 images, ...` and no error.

### Task 10: Pickups and hazards at 2× size

**Files:**
- Create: `tools/art/objects.py`
- Modify: `tools/make_placeholder_art.py`, `assets_src/assets.json`

- [ ] **Step 1: Create `tools/art/objects.py` with these canvases**

Each object is an ASCII grid parsed with `common.grid(text, LEGEND, w, h)`, where `LEGEND` maps `.` to 0 and `1`–`9`, `a`–`f` to colours 1–15 (hex digits), so any grid can use all 16 colours of its bank. Sizes and frame counts are fixed by the game:

| Function | Bank | Frame | Frames | Content |
|---|---|---|---|---|
| `strawberry()` | 2 | 16×16 | 1 | Shaded berry (colours 1–5) with seed flecks (6) in a staggered grid, three-leaf calyx (7–9), outline (15) |
| `golden()` | 2 | 16×16 | 1 | Same shape as `strawberry()` with berry colours mapped 1–5 → 10,10,11,11,12 and white glints (13) |
| `seed()` | 2 | 16×16 | 1 | Small brown seed (14) with a highlight (6), centred, about 8×10 px |
| `sparkle()` | 2 | 16×16 | 3 | Four-point star growing then fading: 6 px, 12 px, 8 px with gaps (13 and 10) |
| `slug()` | 3 | 32×16 | 2 | Slug body (1–3) with spiral shell (4–5), eye stalks; frame 1 body stretched 2 px |
| `puddle()` | 3 | 32×12 | 1 | Flat ellipse of water (6–8) with two white ripple highlights (14) |
| `bramble()` | 3 | 32×32 | 1 | Tangle of thorny stems (9–10) with pale thorn tips (11) |
| `beetle()` | 3 | 32×16 | 2 | Red shell (12–13) with highlight (14), six legs alternating between frames, facing left |
| `bird()` | 4 | 32×24 | 2 | Bird (1–3) with beak (4) and eye; wings up / wings down |
| `bee()` | 4 | 32×24 | 2 | Striped body (5–7), wings (8–9) up / down, facing left |
| `dragonfly()` | 4 | 32×16 | 2 | Long body (10–12), big eye (13–14), four wings (8–9) in two positions, facing left |
| `vine()` | 5 | 32×32 | 2 | Frame 0 stem segment that tiles vertically (top and bottom rows match); frame 1 tip with leaves (4–6) and a small flower (7–8) |

Constraints for every object:
- The sprite fills the same footprint as today's object at 2× (the hitboxes are unchanged), so the main shape spans most of the canvas.
- A 1 px outline (15) on the outer silhouette, light from the top left.
- Facing left for insects (they move towards Mia).
- `vine()` frame 0: row 0 and row 31 identical, so stacked segments join seamlessly.

The module exposes the functions above and nothing else. Draw each grid, call `common.save(name, frames, "sprites", bank)` from the entry point, and look at the result.

- [ ] **Step 2: Wire the objects into `tools/make_placeholder_art.py`**

Add `objects` to the import line (`from art import backgrounds, common, objects`), remove `strawberry`, `golden`, `seed`, `sparkle`, `slug`, `bird`, `bramble`, `puddle`, `vine`, `beetle`, `bee` and `dragonfly` from the old job table, and add to `banked`:

```python
        "strawberry": (lambda: [objects.strawberry()], "sprites", 2),
        "golden":     (lambda: [objects.golden()], "sprites", 2),
        "seed":       (lambda: [objects.seed()], "sprites", 2),
        "sparkle":    (lambda: objects.sparkle(), "sprites", 2),
        "slug":       (lambda: objects.slug(), "sprites", 3),
        "puddle":     (lambda: [objects.puddle()], "sprites", 3),
        "bramble":    (lambda: [objects.bramble()], "sprites", 3),
        "beetle":     (lambda: objects.beetle(), "sprites", 3),
        "bird":       (lambda: objects.bird(), "sprites", 4),
        "bee":        (lambda: objects.bee(), "sprites", 4),
        "dragonfly":  (lambda: objects.dragonfly(), "sprites", 4),
        "vine":       (lambda: objects.vine(), "sprites", 5),
```

`sparkle`, `slug`, `beetle`, `bird`, `bee`, `dragonfly` and `vine` return a list of frames; the others return one grid.

Run: `python3 tools/make_placeholder_art.py --only strawberry golden seed sparkle slug puddle bramble beetle bird bee dragonfly vine`
Expected: twelve lines, for example `assets_src/sprites/slug.png: 2 x 32x16 (bank 3)`.

- [ ] **Step 3: Update their entries in `assets_src/assets.json`**

```json
    {"name": "strawberry",  "file": "sprites/strawberry.png", "frame_w": 16,  "frame_h": 16, "bank": 2},
    {"name": "golden",      "file": "sprites/golden.png",     "frame_w": 16,  "frame_h": 16, "bank": 2},
    {"name": "seed",        "file": "sprites/seed.png",       "frame_w": 16,  "frame_h": 16, "bank": 2},
    {"name": "sparkle",     "file": "sprites/sparkle.png",    "frame_w": 16,  "frame_h": 16, "bank": 2},
    {"name": "slug",        "file": "sprites/slug.png",       "frame_w": 32,  "frame_h": 16, "bank": 3},
    {"name": "bird",        "file": "sprites/bird.png",       "frame_w": 32,  "frame_h": 24, "bank": 4},
    {"name": "bramble",     "file": "sprites/bramble.png",    "frame_w": 32,  "frame_h": 32, "bank": 3},
    {"name": "vine",        "file": "sprites/vine.png",       "frame_w": 32,  "frame_h": 32, "bank": 5},
    {"name": "beetle",      "file": "sprites/beetle.png",     "frame_w": 32,  "frame_h": 16, "bank": 3},
    {"name": "bee",         "file": "sprites/bee.png",        "frame_w": 32,  "frame_h": 24, "bank": 4},
    {"name": "dragonfly",   "file": "sprites/dragonfly.png",  "frame_w": 32,  "frame_h": 16, "bank": 4},
    {"name": "puddle",      "file": "sprites/puddle.png",     "frame_w": 32,  "frame_h": 12, "bank": 3},
```

- [ ] **Step 4: Add a lineup screenshot test**

Add to `test/test_scene/test_main.cpp`, before `int main`:

```cpp
// Every pickup and hazard frame in a row, on the garden sky, for art review.
struct LineupScene : gfx::Scene {
    void drawStrip(gfx::IndexStrip& s) override {
        gfx::fillRows(s, s.y0, s.h, gfx::bankIndex(6, 6));
        struct Item { const gfx::Image4* img; };
        const Item row1[] = {{&assets::strawberry}, {&assets::golden}, {&assets::seed},
                             {&assets::sparkle}, {&assets::slug}, {&assets::puddle}};
        const Item row2[] = {{&assets::bramble}, {&assets::beetle}, {&assets::bird},
                             {&assets::bee}, {&assets::dragonfly}, {&assets::vine}};
        int x = 8;
        for (const Item& it : row1)
            for (int f = 0; f < it.img->frames; ++f) { gfx::drawSprite(s, *it.img, f, x, 40); x += it.img->w + 6; }
        x = 8;
        for (const Item& it : row2)
            for (int f = 0; f < it.img->frames; ++f) { gfx::drawSprite(s, *it.img, f, x, 110); x += it.img->w + 6; }
        for (int f = 0; f < assets::mia.frames; ++f) gfx::drawSprite(s, assets::mia, f, 8 + f * 20, 170);
    }
    bool hudDirty() const override { return true; }
    const gfx::Palette& palette() const override { return assets::kSettingPalettes[0]; }
};

void test_render_lineup() {
    gfx::Renderer r(cap);
    LineupScene sc;
    r.forceFullRedraw();
    r.renderFrame(sc);
    cap.save("10_lineup");
}
```

Register it: `RUN_TEST(test_render_lineup);`. Row 2 runs off the right edge (clipped); that is fine for review. Mia frames overlap in the third row until Task 11 resizes her; that is also fine.

- [ ] **Step 5: Build, render and review**

Run: `python3 tools/png2c.py && pio test -e native -f test_scene`
Expected: `4 test cases: 4 succeeded`.

Convert `.pio/screens/10_lineup.ppm` and `.pio/screens/3_play_jump.ppm` to PNG (the command from Task 8, Step 6) and look at them with the Read tool. Check every object reads clearly at 1× on the panel's 320×240, has a clean outline, faces the right way, and lines up with where it used to be in `3_play_jump`. Show the lineup to the user before committing.

- [ ] **Step 6: Commit**

```bash
git add tools/art/objects.py tools/make_placeholder_art.py assets_src/sprites assets_src/assets.json test/test_scene/test_main.cpp
git commit -m "Detailed pickups and hazards at full resolution

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

### Task 11: Mia at 32×48

**Files:**
- Create: `tools/art/mia.py`
- Modify: `tools/make_placeholder_art.py`, `assets_src/assets.json`

- [ ] **Step 1: Create `tools/art/mia.py`**

Mia is built from hand-drawn parts so the 15 frames stay consistent. The module defines ASCII part grids parsed with `common.grid` (legend: `.` = 0, hex digits `1`–`f` = colours 1–15 of bank 1):

| Part | Size | Notes |
|---|---|---|
| `HEAD` | 20×18 | Face in three-quarter view facing right: hair cap with fringe (1–3), skin (4–6), one eye 2×3 with highlight (12, 13), blush (14), small mouth (10). Outline (15) |
| `PIGTAIL[pose]` | 10×14 | Poses `down`, `mid`, `up`, `flip`; hair tie in dress colour (9). Always drawn in columns 0–9 of the frame, behind the head |
| `TORSO` | 12×10 | Dress bodice (7–10) with short sleeves; arms drawn separately |
| `SKIRT[pose]` | ≤14 wide × 10 | Slim A-line: 10 px at the waist, at most 14 px at the hem. Poses `still`, `swish_l`, `swish_r`, `tuck` |
| `ARM[pose]` | 6×12 | `swing_f`, `swing_b`, `up`, `out`, `tuck` |
| `LEGS[pose]` | 14×12 | Run poses `contact`, `down`, `pass`, `up` (mirrored for the other foot), plus `jump`, `fall`, `slide`, `hurt`; shoes (11) |

`mia_frames()` composes 15 frames on 32×48 canvases with `common.paste` in this table's order. Coordinates are the part's top-left inside the frame; `bob` shifts the whole body up for run bounce.

| Frame | Pigtail | Legs | Arms (front/back) | Skirt | Bob |
|---|---|---|---|---|---|
| 0 run | down | contact | swing_f / swing_b | still | 0 |
| 1 run | mid | down | out / swing_b | swish_l | 1 |
| 2 run | up | pass | swing_b / swing_f | swish_r | 2 |
| 3 run | mid | contact (mirrored) | swing_b / swing_f | still | 0 |
| 4 run | down | down (mirrored) | swing_f / out | swish_l | 1 |
| 5 run | up | pass (mirrored) | swing_f / swing_b | swish_r | 2 |
| 6 jump | down | jump | up / up | swish_l | 0 |
| 7 fall | flip | fall | out / out | swish_r | 0 |
| 8–11 spin | mid, up, flip, down | jump | out / out | swish_l, swish_r, swish_l, swish_r | 0 (frames 9 and 11 mirrored horizontally, except the pigtail stays left) |
| 12 slide | up | slide | tuck / tuck | tuck | body lowered to the bottom 24 rows |
| 13 slide | up | slide, plus a dust puff (colour 13) behind the heel | tuck / tuck | tuck | same as 12 |
| 14 hurt | flip | hurt | up / up | swish_r | 0, eye drawn as an X (12) |

Constraints:
- Feet rest on row 47 in every standing and running frame, so Mia's ground contact matches today's sprite at 2×.
- The pigtail and anything left of column 8 stay outside the hurtbox (the hurtbox ignores the left 4 logical px = 8 screen px).
- Total silhouette within 32×48. In slide frames everything fits in the bottom 24 rows (the slide hurtbox is lower).
- Dress hem at most 14 px wide in every frame, including swish poses.
- Outline (15) around the whole silhouette after composition: run an outline pass that sets 15 on every empty pixel 4-adjacent to a body pixel, as in the brainstorm mockup.

- [ ] **Step 2: Wire Mia into `tools/make_placeholder_art.py`**

Add `mia` to the import line (`from art import backgrounds, common, mia, objects`); in the old job table, remove `"mia"`; add to `banked`:

```python
        "mia":        (lambda: mia.mia_frames(), "sprites", 1),
```

Run: `python3 tools/make_placeholder_art.py --only mia`
Expected: `assets_src/sprites/mia.png: 15 x 32x48 (bank 1)`.

- [ ] **Step 3: Update Mia's entry in `assets_src/assets.json`**

```json
    {"name": "mia",         "file": "sprites/mia.png",        "frame_w": 32,  "frame_h": 48, "bank": 1},
```

- [ ] **Step 4: Build, render and review**

Run: `python3 tools/png2c.py && pio test -e native -f test_scene`
Expected: `4 test cases: 4 succeeded`.

Convert and view `10_lineup`, `2_play_start`, `3_play_jump` and `6_setting_garden` through `9_setting_sunset`. Check:
- the run cycle reads as running when you step through frames 0–5 in the lineup
- the pigtail bounces out of step with the legs
- the dress is a slim A-line, never wider than 14 px at the hem
- Mia's feet sit on the grass in `2_play_start`
- she looks the same in all four settings

Show the lineup and one play screenshot to the user before committing.

- [ ] **Step 5: Run the full native suite in the background**

Run (background): `pio test -e native > .pio/native-tests.log 2>&1; echo "exit $?" >> .pio/native-tests.log`, then `grep -E "test cases|FAILED|exit" .pio/native-tests.log`.
Expected: every suite succeeds (gameplay tests unchanged) and the last line is `exit 0`.

- [ ] **Step 6: Commit**

```bash
git add tools/art/mia.py tools/make_placeholder_art.py assets_src/sprites/mia.png assets_src/assets.json
git commit -m "Detailed Mia at 32x48 with a slim A-line dress

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

---

## Phase E: finish

### Task 12: Remove the old generators that are no longer used

**Files:**
- Modify: `tools/make_placeholder_art.py`

- [ ] **Step 1: Delete dead code**

The old job table now only holds `heart`, `pause` and `logo_berry` (bank 0, `"scale": 2`). Delete the old Mia parts (`MIA_HEAD`, `PIGTAIL`, the legs dictionary, `mia_frame`, `mia_frames`), `STRAWBERRY`, `SEED`, `SPARKLE`, `SLUG`, `BIRD`, `BRAMBLE`, `PUDDLE`, `VINE`, `BEETLE`, `BEE`, `DRAGONFLY`, `golden`, `tiles`, `far_hills` and `mid_hedge` from the file, keeping `HEART`, `PAUSE`, `BIG_STRAWBERRY`, `grid`, `blank`, `paste`, `flip`, `palette_bytes` and `save`. Update the module docstring to say it generates the bank-0 UI images itself and calls `tools/art/` for everything else.

- [ ] **Step 2: Check it still regenerates identical files**

```bash
python3 tools/make_placeholder_art.py && git status --short assets_src
```

Expected: the script lists every image and `git status` shows no changes under `assets_src/` (the generators are deterministic).

- [ ] **Step 3: Commit**

```bash
git add tools/make_placeholder_art.py
git commit -m "Drop the superseded low-resolution art generators

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

### Task 13: Documentation

**Files:**
- Modify: `assets_src/README.md`, `README.md`

- [ ] **Step 1: Rewrite the palette and image sections of `assets_src/README.md`**

Replace the `## Palettes (palettes.json)` and `## Image rules` sections (through the `### Tile ids` table, which stays, with `16x16` changed to `32x32`) with sections that state:
- Art is drawn at screen resolution, 320×240. Each image uses at most 16 colours and names a palette bank in `assets.json`; colour 0 is transparent.
- The bank table from the spec (banks 0–11, 12–15 spare) with each bank's colour roles (the table from Task 9, plus banks 6–11 from Task 7 Step 1).
- Banks with `settings` are recoloured per setting; banks with `all` look the same everywhere.
- The image table with the new sizes: Mia 32×48 × 15, pickups 16×16, slug/beetle/dragonfly 32×16, bird/bee 32×24, bramble/vine 32×32, puddle 32×12, tiles 32×32 × 10, sky 16×208, clouds 320×64, far hills 320×80, near hills 320×64, hedge 320×48, and the bank-0 images (heart, pause, logo strawberry) still drawn at their old size with `"scale": 2`.
- Mia's frame table (unchanged frame meanings) and the hurtbox note, now "the left 8 columns".
- To repaint a file: open it in Aseprite in Indexed mode; the PNG already has the bank's garden colours; use only indices 0–15; keep the canvas size.
- The art generator: `python3 tools/make_placeholder_art.py --only <names>`; hand-edited files must be left out of `--only`.

- [ ] **Step 2: Update `README.md`**

Change the feature line `- 320×240 chunky pixel art (160×120 logical pixels at 2×) with parallax scrolling at 30 fps` to:

```markdown
- Detailed 320×240 pixel art with five parallax layers and four colour themes, at 30 fps
```

and in the project layout block change `src/gfx/     strip renderer, palettes, sprites, tilemap, font (hardware independent)` to `src/gfx/     strip renderer, palette banks, sprites, tilemap, font (hardware independent)`. Add `tools/art/   art generators for the detailed first-pass art` below the `tools/` line.

- [ ] **Step 3: Commit**

```bash
git add assets_src/README.md README.md
git commit -m "Document palette banks and the new art sizes

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
```

### Task 14: Final verification on the board (user) and full test run

**Files:** none changed.

- [ ] **Step 1: Run every test**

Run: `python3 -m unittest discover -s tools -p "test_*.py"` (expect `OK`), then the full native suite in the background as in Task 8 Step 8 (expect `exit 0`).

- [ ] **Step 2: Ask the user to flash and measure**

Ask the user to enable `-DCYD_FPS_OVERLAY=1` locally (not committed), run `pio run -e cyd -t upload`, play through at least two setting changes (past 2,000 m), and report the overlay text. Expected: `30FPS`, worst frame under 28 ms, `LATE0`.

- [ ] **Step 3: If the worst frame is 28 ms or more**

Apply the spec's fallbacks one at a time, re-measuring after each, and commit each separately:
1. Sky as solid dithered bands: in `drawWorld`, replace the `assets::sky` layer with a per-row fill that picks colour `1 + (y - kPlayfieldY) * 8 / 208` of bank 6 and dithers the band boundary with `(x + y) & 1`.
2. Skip sky rows fully covered by the hedge: only draw the sky for `y < kHedgeY + 40`.
3. Clouds at half horizontal resolution: store `clouds.png` at 160×64 and add a `drawRepeatingLayerHalf()` in `image.cpp` that writes each source pixel to two adjacent screen pixels.
4. Merge the near hills into the far hills image and drop the `near_hills` layer.

- [ ] **Step 4: Ask the user to confirm the look on the real screen**

Ask the user whether the art reads well on the panel (colours on the real ST7789 can differ from the PNGs). Adjust `palettes.json` colours if needed, rebuild and re-flash.
