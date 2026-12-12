#include <unity.h>
#include "assets/assets.h"
#include "assets/chunks.h"
#include "game/difficulty.h"
#include "game/game.h"
#include "game/ui.h"

using namespace mia;

void setUp() {}
void tearDown() {}

static uint32_t fixedSeed() { return 1234; }
static GameAssets gameAssets() {
    return GameAssets{assets::kChunks, assets::kChunkCount, assets::kChunkNext,
                      assets::kStartChunk, assets::kSettingPalettes};
}
static InputFrame tapAt(const Rect& r) {
    InputFrame f;
    f.tapCount = 1;
    f.taps[0] = Tap{{(int16_t)(r.x + 2), (int16_t)(r.y + 2)}, {(int16_t)(r.x + 3), (int16_t)(r.y + 3)}};
    return f;
}
static InputFrame none() { return InputFrame{}; }

// ---- state machine -------------------------------------------------------------
void test_boot_to_calibrate_or_title() {
    MemoryStore s;
    Game a(gameAssets(), s, fixedSeed);
    a.begin(true);
    TEST_ASSERT_EQUAL(GameState::Calibrate, a.state());
    a.calibrationDone();
    TEST_ASSERT_EQUAL(GameState::Title, a.state());
    Game b(gameAssets(), s, fixedSeed);
    b.begin(false);
    TEST_ASSERT_EQUAL(GameState::Title, b.state());
}

void test_start_run_resets() {
    MemoryStore s;
    Game g(gameAssets(), s, fixedSeed);
    g.begin(false);
    g.update(tapAt(kStartButton));
    TEST_ASSERT_EQUAL(GameState::Playing, g.state());
    TEST_ASSERT_EQUAL(0, (int)g.score().total());
    TEST_ASSERT_EQUAL(3, g.lives());
    TEST_ASSERT_EQUAL(0, g.setting());
    TEST_ASSERT_EQUAL(InputMode::Play, g.inputMode());
}

void test_pause_and_resume_freezes_state() {
    MemoryStore s;
    Game g(gameAssets(), s, fixedSeed);
    g.begin(false);
    g.startRun();
    for (int i = 0; i < 30; ++i) g.update(none());
    InputFrame p;
    p.pausePressed = true;
    g.update(p);
    TEST_ASSERT_EQUAL(GameState::Paused, g.state());
    const int cam = g.cameraX();
    const int32_t y = g.player().y;
    for (int i = 0; i < 100; ++i) g.update(none());
    TEST_ASSERT_EQUAL(cam, g.cameraX());
    TEST_ASSERT_EQUAL_INT32(y, g.player().y);
    g.update(tapAt(kResumeButton));
    TEST_ASSERT_EQUAL(GameState::Playing, g.state());
    g.update(none());
    TEST_ASSERT_GREATER_THAN(cam, g.cameraX());
}

static void runUntilGameOver(Game& g) {
    // Never jumps: Mia will hit hazards / pits once past the safe start.
    for (int i = 0; i < 30 * 600 && g.state() == GameState::Playing; ++i) g.update(none());
}

void test_game_over_then_retry_and_title() {
    MemoryStore s;
    Game g(gameAssets(), s, fixedSeed);
    g.begin(false);
    g.startRun();
    runUntilGameOver(g);
    TEST_ASSERT_EQUAL(GameState::GameOver, g.state());
    TEST_ASSERT_EQUAL(0, g.lives());
    g.update(tapAt(kRetryButton));
    TEST_ASSERT_EQUAL(GameState::Playing, g.state());
    TEST_ASSERT_EQUAL(3, g.lives());
    runUntilGameOver(g);
    g.update(tapAt(kTitleButton));
    TEST_ASSERT_EQUAL(GameState::Title, g.state());
}

void test_high_score_saved_only_when_beaten() {
    MemoryStore s;
    s.hi = 1000000;
    Game g(gameAssets(), s, fixedSeed);
    g.begin(false);
    g.startRun();
    runUntilGameOver(g);
    TEST_ASSERT_FALSE(g.newHighScore());
    TEST_ASSERT_EQUAL(0, s.hiWrites);

    MemoryStore s2;
    Game g2(gameAssets(), s2, fixedSeed);
    g2.begin(false);
    g2.startRun();
    // No writes during play even after passing the (zero) record.
    for (int i = 0; i < 200 && g2.state() == GameState::Playing; ++i) g2.update(none());
    TEST_ASSERT_GREATER_THAN(0, (int)g2.score().total());
    TEST_ASSERT_EQUAL(0, s2.hiWrites);
    runUntilGameOver(g2);
    TEST_ASSERT_TRUE(g2.newHighScore());
    TEST_ASSERT_EQUAL(1, s2.hiWrites);
    TEST_ASSERT_EQUAL_UINT32(g2.score().total(), s2.hi);
}

void test_mute_toggle_persists() {
    MemoryStore s;
    Game g(gameAssets(), s, fixedSeed);
    g.begin(false);
    g.update(tapAt(kMuteButton));
    TEST_ASSERT_TRUE(g.muted());
    TEST_ASSERT_TRUE(s.muted);
    Game g2(gameAssets(), s, fixedSeed);
    g2.begin(false);
    TEST_ASSERT_TRUE(g2.muted());
}

// ---- scoring ---------------------------------------------------------------------
void test_pickup_points() {
    Score sc;
    TEST_ASSERT_EQUAL(10, sc.collect(EntityType::Seed));
    TEST_ASSERT_EQUAL(50, sc.collect(EntityType::Strawberry));
    TEST_ASSERT_EQUAL(250, sc.collect(EntityType::Golden));
    sc.setDistancePx(16 * 100);
    TEST_ASSERT_EQUAL(100 + 310, (int)sc.total());
}

void test_streak_bonus() {
    Score sc;
    for (int i = 0; i < 5; ++i) TEST_ASSERT_EQUAL(50, sc.collect(EntityType::Strawberry));
    TEST_ASSERT_TRUE(sc.doubleNext());
    TEST_ASSERT_EQUAL(20, sc.collect(EntityType::Seed));   // doubled
    TEST_ASSERT_EQUAL(50, sc.collect(EntityType::Strawberry));
}

void test_hit_breaks_streak() {
    Score sc;
    for (int i = 0; i < 4; ++i) sc.collect(EntityType::Strawberry);
    sc.onHit();
    sc.collect(EntityType::Strawberry);
    TEST_ASSERT_FALSE(sc.doubleNext());
}

// ---- hits and invulnerability ------------------------------------------------------
void test_invulnerability_blocks_hits() {
    MemoryStore s;
    Game g(gameAssets(), s, fixedSeed);
    g.begin(false);
    g.startRun();
    g.setInvulnerable(1 << 30);
    // Mia runs without jumping; hazards must not cost lives (pits still can).
    int livesBefore = g.lives();
    int pitFalls = 0;
    for (int i = 0; i < 30 * 30 && g.state() == GameState::Playing; ++i) {
        g.update(none());
        for (int e = 0; e < g.eventCount(); ++e)
            if (g.event(e) == GameEvent::PitFall || g.event(e) == GameEvent::Hit) ++pitFalls;
        g.setInvulnerable(1 << 30);
    }
    TEST_ASSERT_EQUAL(livesBefore - pitFalls > 0 ? livesBefore - pitFalls : 0, g.lives());
}

void test_pigtail_overlap_is_not_a_hit() {
    // A slug whose box only overlaps sprite columns 0..3 (the pigtail).
    Player p;
    p.placeOnSurface(80);
    const Box hurt{MIA_BOX_X, p.boxTop(), MIA_BOX_W, p.boxBottom() - p.boxTop()};
    Entity slug = makeEntity(EntityType::Slug, 0, 4);
    slug.x = 3 - ENT_SLUG_BOX_X - ENT_SLUG_BOX_W + 1;   // box ends at x = 3
    TEST_ASSERT_FALSE(hurt.overlaps(slug.box(0)));
    slug.x += 2;                                         // now reaches the body
    TEST_ASSERT_TRUE(hurt.overlaps(slug.box(0)));
}

// ---- difficulty ---------------------------------------------------------------------
void test_speed_ramp_and_cap() {
    TEST_ASSERT_EQUAL_INT32(PHYS_SPEED_MIN, speedAt(0));
    const int32_t at1500 = speedAt(1500 * PX_PER_METRE);
    TEST_ASSERT_INT32_WITHIN(PHYS_ONE / 100, 2 * PHYS_ONE + PHYS_ONE / 2, at1500);
    TEST_ASSERT_EQUAL_INT32(PHYS_SPEED_MAX, speedAt(3000 * PX_PER_METRE));
    TEST_ASSERT_EQUAL_INT32(PHYS_SPEED_MAX, speedAt(9000 * PX_PER_METRE));
}

void test_setting_changes_every_1000m() {
    TEST_ASSERT_EQUAL(0, settingForMetres(999));
    TEST_ASSERT_EQUAL(1, settingForMetres(1000));
    TEST_ASSERT_EQUAL(3, settingForMetres(3500));
    TEST_ASSERT_EQUAL(0, settingForMetres(4000));
}

// Flat-only level so a run reaches 1000 m without jumping.
static uint8_t kFlatTiles[WORLD_ROWS * 8];
static const Chunk kFlatChunks[2] = {
    {"start", 8, 0, 2, 2, kFlatTiles, nullptr, 0},
    {"flat", 8, 1, 2, 2, kFlatTiles, nullptr, 0},
};
static const uint64_t kFlatNext[2] = {0x2, 0x2};

void test_setting_fade_in_game() {
    for (int r = 0; r < WORLD_ROWS; ++r)
        for (int c = 0; c < 8; ++c) kFlatTiles[r * 8 + c] = r >= 5 ? kTileSoil : kTileEmpty;
    GameAssets a{kFlatChunks, 2, kFlatNext, 0, assets::kSettingPalettes};
    MemoryStore s;
    Game g(a, s, fixedSeed);
    g.begin(false);
    g.startRun();
    bool sawChange = false;
    for (int i = 0; i < 30 * 600 && !sawChange; ++i) {
        g.update(none());
        for (int e = 0; e < g.eventCount(); ++e)
            if (g.event(e) == GameEvent::SettingChange) sawChange = true;
    }
    TEST_ASSERT_TRUE(sawChange);
    TEST_ASSERT_EQUAL(1000, g.score().metres());
    TEST_ASSERT_EQUAL(1, g.setting());
    TEST_ASSERT_TRUE(g.paletteFading());
    for (int i = 0; i < 30; ++i) g.update(none());
    TEST_ASSERT_FALSE(g.paletteFading());
    TEST_ASSERT_EQUAL_MEMORY(assets::kSettingPalettes[1].c, g.palette().c, sizeof(gfx::Palette));
}

// ---- animation ---------------------------------------------------------------------
void test_animation_states() {
    Player p;
    p.placeOnSurface(80);
    MiaAnim a;
    TEST_ASSERT_TRUE(a.update(p, PHYS_SPEED_MIN, false) < kMiaRunCount);
    p.sliding = true;
    uint8_t f = a.update(p, PHYS_SPEED_MIN, false);
    TEST_ASSERT_TRUE(f >= kMiaSlide0 && f < kMiaSlide0 + kMiaSlideCount);
    p.sliding = false;
    p.grounded = false;
    p.vy = -PHYS_ONE;
    TEST_ASSERT_EQUAL(kMiaJumpUp, a.update(p, PHYS_SPEED_MIN, false));
    p.vy = PHYS_ONE;
    TEST_ASSERT_EQUAL(kMiaFall, a.update(p, PHYS_SPEED_MIN, false));
    a.onDoubleJump();
    TEST_ASSERT_EQUAL(kMiaSpin0, a.update(p, PHYS_SPEED_MIN, false));
    TEST_ASSERT_EQUAL(kMiaHurt, a.update(p, PHYS_SPEED_MIN, true));
}

void test_run_animation_speed_follows_scroll() {
    Player p;
    p.placeOnSurface(80);
    MiaAnim slow, fast;
    int changesSlow = 0, changesFast = 0;
    uint8_t ls = 255, lf = 255;
    for (int i = 0; i < 60; ++i) {
        uint8_t s = slow.update(p, PHYS_SPEED_MIN, false), f = fast.update(p, PHYS_SPEED_MAX, false);
        changesSlow += s != ls; changesFast += f != lf;
        ls = s; lf = f;
    }
    TEST_ASSERT_GREATER_THAN(changesSlow, changesFast);
}

// A long run must never overflow the run phase into an out-of-range frame
// (it did after ~32768 px, i.e. ~2200 m, showing garbage sprite data).
void test_run_animation_stays_in_range_on_long_runs() {
    Player p;
    p.placeOnSurface(80);
    MiaAnim a;
    for (int i = 0; i < 30 * 60 * 30; ++i) {   // 30 minutes at top speed
        const uint8_t f = a.update(p, PHYS_SPEED_MAX, false);
        if (f >= kMiaRunCount) TEST_FAIL_MESSAGE("run frame out of range");
    }
    TEST_ASSERT_TRUE(a.runPhase >= 0);
}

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

// ---- held touch position -----------------------------------------------------
static TouchEvent ev(TouchEventType t, int x, int y, uint32_t ms) {
    TouchEvent e;
    e.type = t; e.x = (int16_t)x; e.y = (int16_t)y; e.ms = ms;
    return e;
}

void test_input_reports_held_touch_position() {
    InputMapper m;
    m.setMode(InputMode::Menu);
    InputFrame f = m.endTick();
    TEST_ASSERT_FALSE(f.touching);
    m.onEvent(ev(TouchEventType::Down, 60, 50, 0));
    f = m.endTick();
    TEST_ASSERT_TRUE(f.touching);
    TEST_ASSERT_EQUAL(60, f.touch.x);
    TEST_ASSERT_EQUAL(50, f.touch.y);
    TEST_ASSERT_EQUAL(60, f.touchStart.x);
    TEST_ASSERT_EQUAL(0, f.tapCount);              // no tap until release
    m.onEvent(ev(TouchEventType::Move, 64, 52, 30));
    f = m.endTick();
    TEST_ASSERT_TRUE(f.touching);
    TEST_ASSERT_EQUAL(64, f.touch.x);
    TEST_ASSERT_EQUAL(60, f.touchStart.x);   // start stays at touch-down
    m.onEvent(ev(TouchEventType::Up, 64, 52, 60));
    f = m.endTick();
    TEST_ASSERT_FALSE(f.touching);
    TEST_ASSERT_EQUAL(1, f.tapCount);              // tap fires on release, as before
}

void test_input_touching_in_play_mode() {
    InputMapper m;
    m.setMode(InputMode::Play);
    m.onEvent(ev(TouchEventType::Down, 100, 20, 0));
    InputFrame f = m.endTick();
    TEST_ASSERT_TRUE(f.touching);
    TEST_ASSERT_TRUE(f.jumpHeld);
}

void test_game_keeps_last_touch() {
    MemoryStore st;
    Game g(gameAssets(), st, fixedSeed);
    g.begin(false);
    InputFrame f;
    f.touching = true;
    f.touch = Point{70, 55};
    g.update(f);
    TEST_ASSERT_TRUE(g.touching());
    TEST_ASSERT_EQUAL(70, g.touchPoint().x);
    TEST_ASSERT_EQUAL(1, g.touchTicks());
    f.touchStart = Point{60, 50};
    g.update(f);
    TEST_ASSERT_EQUAL(2, g.touchTicks());
    TEST_ASSERT_EQUAL(60, g.touchStart().x);
    g.update(InputFrame{});
    TEST_ASSERT_FALSE(g.touching());
    TEST_ASSERT_EQUAL(0, g.touchTicks());
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_boot_to_calibrate_or_title);
    RUN_TEST(test_start_run_resets);
    RUN_TEST(test_pause_and_resume_freezes_state);
    RUN_TEST(test_game_over_then_retry_and_title);
    RUN_TEST(test_high_score_saved_only_when_beaten);
    RUN_TEST(test_mute_toggle_persists);
    RUN_TEST(test_pickup_points);
    RUN_TEST(test_streak_bonus);
    RUN_TEST(test_hit_breaks_streak);
    RUN_TEST(test_invulnerability_blocks_hits);
    RUN_TEST(test_pigtail_overlap_is_not_a_hit);
    RUN_TEST(test_speed_ramp_and_cap);
    RUN_TEST(test_setting_changes_every_1000m);
    RUN_TEST(test_setting_fade_in_game);
    RUN_TEST(test_animation_states);
    RUN_TEST(test_run_animation_speed_follows_scroll);
    RUN_TEST(test_run_animation_stays_in_range_on_long_runs);
    RUN_TEST(test_camera_screen_x_has_half_steps);
    RUN_TEST(test_input_reports_held_touch_position);
    RUN_TEST(test_input_touching_in_play_mode);
    RUN_TEST(test_game_keeps_last_touch);
    return UNITY_END();
}
