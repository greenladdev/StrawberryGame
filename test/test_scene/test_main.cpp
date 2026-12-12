// Renders each screen through the real strip renderer into PPM images under
// .pio/screens/ so layouts can be reviewed without the board. Also checks the
// renderer's frame coverage and HUD dirty behaviour with the real scene.
#include <unity.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "assets/assets.h"
#include "assets/chunks.h"
#include "game/cal_scene.h"
#include "game/game.h"
#include "game/scene.h"
#include "game/ui.h"
#include "game/widgets.h"
#include "gfx/renderer.h"

using namespace mia;

void setUp() {}
void tearDown() {}

struct CapturePresenter : gfx::Presenter {
    alignas(4) uint16_t bufs[2][gfx::kPanelW * gfx::kMaxStripRows];
    uint16_t frame[gfx::kPanelH][gfx::kPanelW];
    int rowsPushed = 0;
    uint16_t* buffer(int i) override { return bufs[i]; }
    void beginFrame() override { rowsPushed = 0; }
    void push(int y, int rows, int i) override {
        memcpy(&frame[y][0], bufs[i], (size_t)rows * gfx::kPanelW * 2);
        rowsPushed += rows;
    }
    void save(const char* name) {
        mkdir(".pio/screens", 0755);
        char path[128];
        snprintf(path, sizeof path, ".pio/screens/%s.ppm", name);
        FILE* f = fopen(path, "wb");
        if (!f) return;
        fprintf(f, "P6 %d %d 255\n", gfx::kPanelW, gfx::kPanelH);
        for (int y = 0; y < gfx::kPanelH; ++y)
            for (int x = 0; x < gfx::kPanelW; ++x) {
                const uint16_t v = gfx::swap16(frame[y][x]);
                const uint8_t rgb[3] = {(uint8_t)((v >> 11) << 3), (uint8_t)(((v >> 5) & 63) << 2),
                                        (uint8_t)((v & 31) << 3)};
                fwrite(rgb, 1, 3, f);
            }
        fclose(f);
    }
};

static CapturePresenter cap;
static uint32_t seed() { return 2024; }
static GameAssets ga() {
    return GameAssets{assets::kChunks, assets::kChunkCount, assets::kChunkNext,
                      assets::kStartChunk, assets::kSettingPalettes};
}
static InputFrame tapAt(const Rect& r) {
    InputFrame f;
    f.tapCount = 1;
    f.taps[0] = Tap{{(int16_t)(r.x + 2), (int16_t)(r.y + 2)}, {(int16_t)(r.x + 2), (int16_t)(r.y + 2)}};
    return f;
}

static void shot(gfx::Renderer& r, GameScene& sc, const char* name) {
    sc.prepare();
    r.forceFullRedraw();
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(gfx::kPanelH, cap.rowsPushed);
    cap.save(name);
}

void test_render_all_screens() {
    MemoryStore st;
    st.hi = 4200;
    Game g(ga(), st, seed);
    GameScene sc(g);
    gfx::Renderer r(cap);
    g.begin(false);
    while (g.tick() % 90 != 7) g.update(InputFrame{});
    shot(r, sc, "1_title");
    while (g.tick() % 90 != 40) g.update(InputFrame{});
    shot(r, sc, "1b_title_no_sparkle");
    {
        // A finger held on START draws it pressed; a held touch is not a tap.
        InputFrame held;
        held.touching = true;
        held.touch = Point{(int16_t)(kStartButton.x + 4), (int16_t)(kStartButton.y + 4)};
        held.touchStart = held.touch;
        g.update(held);
        shot(r, sc, "1c_title_pressed");
        TEST_ASSERT_EQUAL(GameState::Title, g.state());
        g.update(InputFrame{});
    }

    g.update(tapAt(kStartButton));
    for (int i = 0; i < 120; ++i) g.update(InputFrame{});
    shot(r, sc, "2_play_start");

    // Jump mid-run for a more interesting frame.
    InputFrame j;
    j.jumpPresses = 1;
    j.jumpHeld = true;
    for (int i = 0; i < 300 && g.state() == GameState::Playing; ++i) {
        g.setInvulnerable(2);
        g.update(InputFrame{});
    }
    g.update(j);
    for (int i = 0; i < 6; ++i) { InputFrame h; h.jumpHeld = true; g.update(h); }
    shot(r, sc, "3_play_jump");

    InputFrame p;
    p.pausePressed = true;
    g.update(p);
    shot(r, sc, "4_paused");
    {
        // A finger held on RESUME draws it pressed; a held touch is not a tap.
        InputFrame held;
        held.touching = true;
        held.touch = Point{(int16_t)(kResumeButton.x + 4), (int16_t)(kResumeButton.y + 4)};
        held.touchStart = held.touch;
        g.update(held);
        shot(r, sc, "4b_paused_pressed");
        TEST_ASSERT_EQUAL(GameState::Paused, g.state());
        g.update(InputFrame{});
    }
    g.update(tapAt(kResumeButton));

    for (int i = 0; i < 30 * 600 && g.state() == GameState::Playing; ++i) g.update(InputFrame{});
    for (int i = 0; i < 8; ++i) g.update(InputFrame{});
    shot(r, sc, "5_game_over");
    TEST_ASSERT_FALSE(g.newHighScore());
}

void test_render_new_high_score() {
    MemoryStore st;
    st.hi = 0;
    Game g(ga(), st, seed);
    GameScene sc(g);
    gfx::Renderer r(cap);
    g.begin(false);
    g.update(tapAt(kStartButton));
    for (int i = 0; i < 30 * 600 && g.state() == GameState::Playing; ++i) g.update(InputFrame{});
    TEST_ASSERT_EQUAL(GameState::GameOver, g.state());
    TEST_ASSERT_TRUE(g.newHighScore());
    for (int i = 0; i < 8; ++i) g.update(InputFrame{});
    while (!((g.tick() >> 3) & 1)) g.update(InputFrame{});
    shot(r, sc, "5b_game_over_high_score");
}

void test_hud_only_redrawn_when_changed() {
    MemoryStore st;
    Game g(ga(), st, seed);
    GameScene sc(g);
    gfx::Renderer r(cap);
    g.begin(false);
    g.startRun();
    g.update(InputFrame{});
    sc.prepare();
    r.renderFrame(sc);
    // Next frame with nothing changed: HUD skipped.
    sc.prepare();
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(gfx::kPanelH - gfx::kHudH, cap.rowsPushed);
}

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
        g.setInvulnerable(0);   // otherwise Mia may be in a blink-off frame
        g.debugSetSetting(st);
        shot(r, sc, kNames[st]);
        TEST_ASSERT_EQUAL_MEMORY(assets::kSettingPalettes[st].c, g.palette().c, sizeof(gfx::Palette));
    }
}

// Every pickup, hazard and Mia frame on the garden sky, for art review.
struct LineupScene : gfx::Scene {
    void drawStrip(gfx::IndexStrip& s) override {
        gfx::fillRows(s, s.y0, s.h, gfx::bankIndex(6, 6));
        const gfx::Image4* const rows[3][6] = {
            {&assets::strawberry, &assets::golden, &assets::seed, &assets::sparkle, &assets::slug,
             &assets::puddle},
            {&assets::bramble, &assets::beetle, &assets::bird, &assets::bee, nullptr, nullptr},
            {&assets::dragonfly, &assets::vine, nullptr, nullptr, nullptr, nullptr},
        };
        const int rowY[3] = {36, 56, 92};
        for (int r = 0; r < 3; ++r) {
            int x = 8;
            for (const gfx::Image4* img : rows[r]) {
                if (!img) continue;
                for (int f = 0; f < img->frames; ++f) {
                    gfx::drawSprite(s, *img, f, x, rowY[r]);
                    x += img->w + 6;
                }
            }
        }
        // Mia's 15 frames (32x48): 8 per row, 34 px apart, on two rows.
        for (int f = 0; f < assets::mia.frames; ++f) {
            gfx::drawSprite(s, assets::mia, f, 8 + (f % 8) * 34, 128 + (f / 8) * 54);
        }
    }
    bool hudDirty() const override { return true; }
    const gfx::Palette& palette() const override { return assets::kSettingPalettes[0]; }
};

void test_render_lineup() {
    gfx::Renderer r(cap);
    LineupScene sc;
    r.forceFullRedraw();
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(gfx::kPanelH, cap.rowsPushed);
    cap.save("10_lineup");
}

// Cards: every pixel inside the card is drawn; nothing outside it.
void test_card_covers_exactly_its_rect() {
    static gfx::IndexStrip s;
    const int sizes[][2] = {{16, 16}, {17, 19}, {40, 23}, {256, 184}};
    for (const auto& sz : sizes) {
        for (int y0 = 0; y0 < gfx::kScreenH; y0 += gfx::kMaxStripRows) {
            s.y0 = y0; s.h = gfx::kMaxStripRows;
            if (s.y0 + s.h > gfx::kScreenH) s.h = gfx::kScreenH - s.y0;
            gfx::fillRows(s, s.y0, s.h, 0);
            const int x = 31, y = 40;
            drawCardPx(s, x, y, sz[0], sz[1], false);   // no vines, for an exact check
            for (int yy = s.y0; yy < s.y0 + s.h; ++yy)
                for (int xx = 0; xx < gfx::kScreenW; ++xx) {
                    const bool inside = xx >= x && xx < x + sz[0] && yy >= y && yy < y + sz[1];
                    const bool corner = (xx - x < 3 || x + sz[0] - 1 - xx < 3) &&
                                        (yy - y < 3 || y + sz[1] - 1 - yy < 3);
                    if (!inside) TEST_ASSERT_EQUAL_HEX8(0, s.row(yy)[xx]);
                    else if (!corner) TEST_ASSERT_NOT_EQUAL(0, s.row(yy)[xx]);
                }
        }
    }
}

// A button draws pressed only while a touch is inside its rect.
void test_button_pressed_state_follows_touch() {
    const Rect r = kStartButton;
    const Point in{(int16_t)(r.x + 1), (int16_t)(r.y + 1)};
    const Point out{(int16_t)(r.x + r.w), r.y};
    TEST_ASSERT_TRUE(buttonPressed(r, true, in, in, 1));
    TEST_ASSERT_FALSE(buttonPressed(r, false, in, in, 1));
    TEST_ASSERT_FALSE(buttonPressed(r, true, out, in, 1));               // finger slid off
    TEST_ASSERT_FALSE(buttonPressed(r, true, in, out, 1));               // touch began outside: no tap
    TEST_ASSERT_TRUE(buttonPressed(r, true, in, in, kTapMaxTicks));
    TEST_ASSERT_FALSE(buttonPressed(r, true, in, in, kTapMaxTicks + 1));  // held too long: no tap
}

void test_title_sparkle_follows_tick() {
    // The sparkle shows only during the first 15 ticks of every 90.
    TEST_ASSERT_TRUE(titleSparkleVisible(0));
    TEST_ASSERT_TRUE(titleSparkleVisible(14));
    TEST_ASSERT_FALSE(titleSparkleVisible(15));
    TEST_ASSERT_FALSE(titleSparkleVisible(89));
    TEST_ASSERT_TRUE(titleSparkleVisible(90));
    // Bob cycles 0,1,2,1 (screen px) every 12 ticks.
    TEST_ASSERT_EQUAL(0, titleBerryBob(0));
    TEST_ASSERT_EQUAL(1, titleBerryBob(12));
    TEST_ASSERT_EQUAL(2, titleBerryBob(24));
    TEST_ASSERT_EQUAL(1, titleBerryBob(36));
    TEST_ASSERT_EQUAL(0, titleBerryBob(48));
}

void test_render_calibration() {
    gfx::Renderer r(cap);
    CalibrationScene sc;
    sc.setTargets(2);                       // targets 0-1 done, 2 pending, 3 hidden
    sc.setMessage(CalibrationScene::Message::None);
    r.forceFullRedraw();
    r.renderFrame(sc);
    TEST_ASSERT_EQUAL(gfx::kPanelH, cap.rowsPushed);
    cap.save("11_calibration");
    sc.setTargets(4);
    sc.setMessage(CalibrationScene::Message::Retry);
    r.forceFullRedraw();
    r.renderFrame(sc);
    cap.save("11b_calibration_retry");
    sc.setMessage(CalibrationScene::Message::Thanks);
    r.forceFullRedraw();
    r.renderFrame(sc);
    cap.save("11c_calibration_thanks");
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_render_all_screens);
    RUN_TEST(test_render_new_high_score);
    RUN_TEST(test_hud_only_redrawn_when_changed);
    RUN_TEST(test_render_each_setting);
    RUN_TEST(test_render_lineup);
    RUN_TEST(test_card_covers_exactly_its_rect);
    RUN_TEST(test_button_pressed_state_follows_touch);
    RUN_TEST(test_title_sparkle_follows_tick);
    RUN_TEST(test_render_calibration);
    return UNITY_END();
}
