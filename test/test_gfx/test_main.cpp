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

// ---- 2x2 expansion --------------------------------------------------------
void test_single_logical_pixel_becomes_2x2_block() {
    static uint8_t idx[kLogicalW * 6];
    memset(idx, 0, sizeof idx);
    idx[5 * kLogicalW + 10] = 3;   // logical (10, 5) within a 6-row strip
    Palette p{};
    p.c[3] = rgb565(255, 0, 0);
    static uint16_t out[kPanelW * 12];
    expandStrip(idx, 6, toPanelPalette(p), out);

    int changed = 0;
    for (int y = 0; y < 12; ++y)
        for (int x = 0; x < kPanelW; ++x)
            if (out[y * kPanelW + x] != 0) {
                ++changed;
                TEST_ASSERT_TRUE(x == 20 || x == 21);
                TEST_ASSERT_TRUE(y == 10 || y == 11);
                TEST_ASSERT_EQUAL_HEX16(swap16(rgb565(255, 0, 0)), out[y * kPanelW + x]);
            }
    TEST_ASSERT_EQUAL(4, changed);
}

// ---- parallax ----------------------------------------------------------------
void test_parallax_ratios() {
    // Camera moves 8 px: tilemap 8, mid 4, far 2, sky 0.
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

void test_palette_fade_reaches_target_exactly() {
    Palette a{}, b{};
    for (int i = 0; i < kPaletteSize; ++i) { a.c[i] = rgb565(0, 0, 0); b.c[i] = rgb565(255, 128, 64); }
    PaletteFader f;
    f.set(a);
    f.fadeTo(b, 30);
    for (int i = 0; i < 15; ++i) f.tick();
    TEST_ASSERT_TRUE(f.fading());
    TEST_ASSERT_NOT_EQUAL(a.c[0], f.current().c[0]);
    TEST_ASSERT_NOT_EQUAL(b.c[0], f.current().c[0]);
    for (int i = 0; i < 15; ++i) f.tick();
    TEST_ASSERT_FALSE(f.fading());
    TEST_ASSERT_EQUAL_MEMORY(b.c, f.current().c, sizeof b.c);
}

void test_mia_colours_preserved() {
    Palette setting{}, mia{};
    for (int i = 0; i < kPaletteSize; ++i) { setting.c[i] = 0x1111; mia.c[i] = 0x2222; }
    Palette p = withMiaColours(setting, mia);
    for (int i = 0; i < kMiaFirstIndex; ++i) TEST_ASSERT_EQUAL_HEX16(0x1111, p.c[i]);
    for (int i = kMiaFirstIndex; i < kPaletteSize; ++i) TEST_ASSERT_EQUAL_HEX16(0x2222, p.c[i]);
}

// ---- sprite blit ---------------------------------------------------------------
static const uint8_t kSprite2x2[] = {0x10, 0x23};   // row0: 1,0  row1: 2,3
void test_sprite_transparency_flip_and_clip() {
    Image4 img{2, 2, 1, kSprite2x2};
    IndexStrip s;
    s.y0 = 10; s.h = 4;
    fillRows(s, 10, 4, 9);
    drawSprite(s, img, 0, 0, 10);
    TEST_ASSERT_EQUAL(1, s.row(10)[0]);
    TEST_ASSERT_EQUAL(9, s.row(10)[1]);   // index 0 is transparent
    TEST_ASSERT_EQUAL(3, s.row(11)[1]);
    drawSprite(s, img, 0, 4, 10, /*flip=*/true);
    TEST_ASSERT_EQUAL(9, s.row(10)[4]);
    TEST_ASSERT_EQUAL(1, s.row(10)[5]);
    // Clipped above/left: only row 1, col 1 lands at (0, 10).
    drawSprite(s, img, 0, -1, 9);
    TEST_ASSERT_EQUAL(3, s.row(10)[0]);
}

// ---- tilemap -----------------------------------------------------------------
static uint8_t kTiles[2 * 128];   // tile 0 unused, tile 1 solid index 5
struct Ground : TileSource {
    uint8_t tileAt(int col, int row) const override { return (row == 1 && col % 2 == 0) ? 1 : 0; }
};
void test_tilemap_scrolls_by_camera() {
    memset(kTiles + 128, 0x55, 128);
    Image4 tiles{16, 16, 2, kTiles};
    Ground g;
    IndexStrip s;
    s.y0 = 16; s.h = 16;
    fillRows(s, 16, 16, 0);
    drawTilemap(s, tiles, g, 2, /*cameraX=*/8, /*worldTopY=*/0);   // row 1 at y 16
    TEST_ASSERT_EQUAL(5, s.row(16)[0]);    // col 0 covers x -8..7
    TEST_ASSERT_EQUAL(5, s.row(16)[7]);
    TEST_ASSERT_EQUAL(0, s.row(16)[8]);    // col 1 empty
    TEST_ASSERT_EQUAL(5, s.row(16)[24]);   // col 2
}

// ---- font --------------------------------------------------------------------
void test_text_width_and_draw() {
    TEST_ASSERT_EQUAL(4 * 3 - 1, textWidth("ABC"));
    IndexStrip s;
    s.y0 = 0; s.h = 8;
    fillRows(s, 0, 8, 0);
    drawText(s, 0, 0, "1", 7);
    TEST_ASSERT_EQUAL(7, s.row(0)[1]);   // '1' top row: .#.
    TEST_ASSERT_EQUAL(0, s.row(0)[0]);
    TEST_ASSERT_EQUAL(7, s.row(4)[0]);   // bottom row: ###
}

// ---- renderer --------------------------------------------------------------------
struct FakePresenter : Presenter {
    uint16_t bufs[2][kPanelW * 2 * kMaxStripRows];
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
    Renderer r(fp);
    FlatScene sc;
    r.renderFrame(sc);   // first frame always draws HUD
    TEST_ASSERT_EQUAL(1 + kPlayfieldStrips, r.lastStripCount());
    TEST_ASSERT_EQUAL(kPanelH, fp.panelRows);
    fp.panelRows = 0;
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(kPlayfieldStrips, r.lastStripCount());
    TEST_ASSERT_EQUAL(kPanelH - kHudH * kScale, fp.panelRows);
    sc.dirty = true;
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(1 + kPlayfieldStrips, r.lastStripCount());
}

void test_renderer_memory_budget() {
    const int total = Renderer::kIndexBytes + 2 * Renderer::kPanelBufferBytes;
    TEST_ASSERT_LESS_OR_EQUAL(64 * 1024, total);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_single_logical_pixel_becomes_2x2_block);
    RUN_TEST(test_parallax_ratios);
    RUN_TEST(test_palette_blend_endpoints);
    RUN_TEST(test_palette_fade_reaches_target_exactly);
    RUN_TEST(test_mia_colours_preserved);
    RUN_TEST(test_sprite_transparency_flip_and_clip);
    RUN_TEST(test_tilemap_scrolls_by_camera);
    RUN_TEST(test_text_width_and_draw);
    RUN_TEST(test_renderer_skips_clean_hud);
    RUN_TEST(test_renderer_memory_budget);
    return UNITY_END();
}
