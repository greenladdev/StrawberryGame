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

// ---- pinning tests for the fast drawing loops -------------------------------------
static const uint8_t kSprite4x2[] = {0x12, 0x03, 0x45, 0x67};   // row0: 1,2,0,3  row1: 4,5,6,7
static void expectRow(IndexStrip& s, int y, int x, const uint8_t* want, int n) {
    for (int i = 0; i < n; ++i) TEST_ASSERT_EQUAL_HEX8(want[i], s.row(y)[x + i]);
}
void test_sprite_odd_x_clipped_left_and_right_flipped_or_not() {
    Image4 img{4, 2, 1, 5, kSprite4x2};
    static IndexStrip s;
    s.y0 = 0; s.h = 2;
    // left clip, x = -1, not flipped: source x 1..3 land at 0..2
    fillRows(s, 0, 2, 9);
    drawSprite(s, img, 0, -1, 0);
    const uint8_t l0[] = {0x52, 9, 0x53, 9}, l1[] = {0x55, 0x56, 0x57, 9};
    expectRow(s, 0, 0, l0, 4); expectRow(s, 1, 0, l1, 4);
    // left clip, flipped: source x 2,1,0
    fillRows(s, 0, 2, 9);
    drawSprite(s, img, 0, -1, 0, true);
    const uint8_t lf0[] = {9, 0x52, 0x51, 9}, lf1[] = {0x56, 0x55, 0x54, 9};
    expectRow(s, 0, 0, lf0, 4); expectRow(s, 1, 0, lf1, 4);
    // right clip, x = kScreenW - 3, not flipped: source x 0..2
    fillRows(s, 0, 2, 9);
    drawSprite(s, img, 0, kScreenW - 3, 0);
    const uint8_t r0[] = {9, 0x51, 0x52, 9}, r1[] = {9, 0x54, 0x55, 0x56};
    expectRow(s, 0, kScreenW - 4, r0, 4); expectRow(s, 1, kScreenW - 4, r1, 4);
    // right clip, flipped: source x 3,2,1
    fillRows(s, 0, 2, 9);
    drawSprite(s, img, 0, kScreenW - 3, 0, true);
    const uint8_t rf0[] = {9, 0x53, 9, 0x52}, rf1[] = {9, 0x57, 0x56, 0x55};
    expectRow(s, 0, kScreenW - 4, rf0, 4); expectRow(s, 1, kScreenW - 4, rf1, 4);
    TEST_ASSERT_EQUAL_HEX8(9, s.row(0)[0]);   // nothing written elsewhere
}

void test_repeating_layer_odd_and_negative_scroll() {
    Image4 img{4, 1, 1, 7, kLayer4x1};   // 1,2,0,3
    static IndexStrip s;
    s.y0 = 0; s.h = 1;
    const int scrolls[] = {3, -1, -3, 5, -5};
    // expected first four pixels per scroll (source colours starting at scroll mod 4)
    const int colours[] = {1, 2, 0, 3};
    for (int t = 0; t < 5; ++t) {
        fillRows(s, 0, 1, 9);
        drawRepeatingLayer(s, img, 0, scrolls[t]);
        int start = ((scrolls[t] % 4) + 4) % 4;
        for (int x = 0; x < kScreenW; ++x) {
            const int c = colours[(start + x) % 4];
            TEST_ASSERT_EQUAL_HEX8(c ? (0x70 | c) : 9, s.row(0)[x]);
        }
    }
}

void test_repeating_layer_full_width_matches_pixel_reference() {
    static uint8_t data[kScreenW / 2];
    for (int i = 0; i < kScreenW / 2; ++i) data[i] = (uint8_t)((i * 37 + 11) % 256) & (i % 5 ? 0xFF : 0x00);
    Image4 img{kScreenW, 1, 1, 4, data};
    static IndexStrip s;
    s.y0 = 0; s.h = 1;
    const int scrolls[] = {0, 1, 2, 159, 318, 319, 320, 321, -7};
    for (int t = 0; t < 9; ++t) {
        fillRows(s, 0, 1, 9);
        drawRepeatingLayer(s, img, 0, scrolls[t]);
        const int start = ((scrolls[t] % kScreenW) + kScreenW) % kScreenW;
        for (int x = 0; x < kScreenW; ++x) {
            const uint8_t c = img.pixel(0, (start + x) % kScreenW, 0);
            TEST_ASSERT_EQUAL_HEX8(c ? (0x40 | c) : 9, s.row(0)[x]);
        }
    }
}

void test_expand_odd_rows_distinct_palette() {
    static uint8_t idx[kScreenW * 3];
    for (int i = 0; i < kScreenW * 3; ++i) idx[i] = (uint8_t)(i * 7 + 3);
    static Palette p{};
    for (int i = 0; i < kPaletteSize; ++i) p.c[i] = (uint16_t)(0x0101 * i + 0x1234);
    static uint16_t out[kScreenW * 3 + 2];
    out[kScreenW * 3] = 0xBEEF;
    expandStrip(idx, 3, toPanelPalette(p), out);
    for (int i = 0; i < kScreenW * 3; ++i)
        TEST_ASSERT_EQUAL_HEX16(swap16(p.c[idx[i]]), out[i]);
    TEST_ASSERT_EQUAL_HEX16(0xBEEF, out[kScreenW * 3]);   // no overrun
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
// Two-glyph test font: 'A' is 3 px wide (fill 1, outline 15), 'B' is 2 px wide (fill 2).
static const uint8_t kFontPx[] = {
    // frame 'A' (4x2): row0 1,1,15,0  row1 3,0,0,0
    0x11, 0xF0, 0x30, 0x00,
    // frame 'B' (4x2): row0 2,2,0,0   row1 0,0,0,0
    0x22, 0x00, 0x00, 0x00,
};
static const uint8_t kFontW[] = {3, 2};
static const Image4 kFontSheet{4, 2, 2, 13, kFontPx};
static const Font kTestFont{&kFontSheet, "AB", kFontW, 1, 3};

void test_text_width_sums_glyphs_spacing_and_spaces() {
    TEST_ASSERT_EQUAL(0, textWidth("", kTestFont));
    TEST_ASSERT_EQUAL(3, textWidth("A", kTestFont));
    TEST_ASSERT_EQUAL(3 + 1 + 2, textWidth("AB", kTestFont));
    TEST_ASSERT_EQUAL(3 + 1 + 3 + 1 + 2, textWidth("A B", kTestFont));
    TEST_ASSERT_EQUAL(3 + 1 + 2, textWidth("ab", kTestFont));   // lower case maps to upper
    TEST_ASSERT_EQUAL(3, textWidth("A#", kTestFont));           // unknown chars are skipped
}

void test_draw_text_places_glyphs_and_shifts_only_fill_colours() {
    static IndexStrip s;
    s.y0 = 0; s.h = 2;
    fillRows(s, 0, 2, 9);
    const int end = drawText(s, 10, 0, "AB", kTestFont, TextColour::Gold);
    TEST_ASSERT_EQUAL(10 + 3 + 1 + 2, end);
    TEST_ASSERT_EQUAL_HEX8(0xD4, s.row(0)[10]);   // fill 1 + 3 (gold), bank 13
    TEST_ASSERT_EQUAL_HEX8(0xD4, s.row(0)[11]);
    TEST_ASSERT_EQUAL_HEX8(0xDF, s.row(0)[12]);   // outline unchanged
    TEST_ASSERT_EQUAL_HEX8(9, s.row(0)[13]);      // transparent / spacing
    TEST_ASSERT_EQUAL_HEX8(0xD6, s.row(1)[10]);   // fill 3 + 3
    TEST_ASSERT_EQUAL_HEX8(0xD5, s.row(0)[14]);   // 'B' fill 2 + 3
    fillRows(s, 0, 2, 9);
    drawText(s, 0, 0, "A", kTestFont, TextColour::Red);
    TEST_ASSERT_EQUAL_HEX8(0xD7, s.row(0)[0]);    // fill 1 + 6 (red)
    fillRows(s, 0, 2, 9);
    drawText(s, 0, 0, "A", kTestFont, TextColour::White);
    TEST_ASSERT_EQUAL_HEX8(0xD1, s.row(0)[0]);
}

void test_draw_text_clips_at_screen_edges() {
    static IndexStrip s;
    s.y0 = 0; s.h = 2;
    fillRows(s, 0, 2, 9);
    drawText(s, -1, 0, "A", kTestFont, TextColour::White);        // column 0 off screen
    TEST_ASSERT_EQUAL_HEX8(0xD1, s.row(0)[0]);
    TEST_ASSERT_EQUAL_HEX8(0xDF, s.row(0)[1]);
    drawText(s, kScreenW - 1, 0, "A", kTestFont, TextColour::White);
    TEST_ASSERT_EQUAL_HEX8(0xD1, s.row(0)[kScreenW - 1]);         // no write past the row
}

// ---- renderer --------------------------------------------------------------------
struct FakePresenter : Presenter {
    alignas(4) uint16_t bufs[2][kPanelW * kMaxStripRows];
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
    RUN_TEST(test_sprite_odd_x_clipped_left_and_right_flipped_or_not);
    RUN_TEST(test_repeating_layer_odd_and_negative_scroll);
    RUN_TEST(test_repeating_layer_full_width_matches_pixel_reference);
    RUN_TEST(test_expand_odd_rows_distinct_palette);
    RUN_TEST(test_tilemap_uses_tile_image_size_and_scrolls);
    RUN_TEST(test_text_width_sums_glyphs_spacing_and_spaces);
    RUN_TEST(test_draw_text_places_glyphs_and_shifts_only_fill_colours);
    RUN_TEST(test_draw_text_clips_at_screen_edges);
    RUN_TEST(test_renderer_skips_clean_hud);
    RUN_TEST(test_renderer_memory_budget);
    return UNITY_END();
}
