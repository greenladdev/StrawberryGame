#include <unity.h>
#include "game/entities.h"
#include "game/player.h"

using namespace mia;

void setUp() {}
void tearDown() {}

// Ground 2 rows deep (surface y = 80) with optional gap and platform.
struct TestWorld : TileQuery {
    int gapFrom = 1 << 30, gapTo = 1 << 30;   // columns [gapFrom, gapTo) are pits
    int platCol0 = -1, platCol1 = -1, platRow = 3;
    uint8_t tile(int col, int row) const override {
        if (row >= 5 && !(col >= gapFrom && col < gapTo)) return kTileSoil;
        if (row == platRow && col >= platCol0 && col <= platCol1) return kTilePlatform;
        return kTileEmpty;
    }
};

static int peakHeight(int holdTicks) {
    TestWorld w;
    Player p;
    p.placeOnSurface(80);
    const int startTop = p.top();
    int best = startTop;
    for (int t = 0; t < 60; ++t) {
        PlayerInput in;
        in.jumpPresses = (t == 0);
        in.jumpHeld = t < holdTicks;
        p.step(w, 0, in);
        if (p.top() < best) best = p.top();
    }
    return startTop - best;
}

void test_short_hop_at_most_half_of_full_jump() {
    const int hop = peakHeight(0);
    const int full = peakHeight(60);
    TEST_ASSERT_GREATER_THAN(20, full);
    TEST_ASSERT_LESS_OR_EQUAL(full / 2, hop);
    TEST_ASSERT_GREATER_THAN(0, hop);
}

void test_double_jump_only_once() {
    TestWorld w;
    Player p;
    p.placeOnSurface(80);
    PlayerInput press;
    press.jumpPresses = 1;
    press.jumpHeld = true;
    p.step(w, 0, press);                       // ground jump
    TEST_ASSERT_TRUE(p.justJumped);
    PlayerInput hold;
    hold.jumpHeld = true;
    for (int i = 0; i < 5; ++i) p.step(w, 0, hold);
    p.step(w, 0, press);                       // double jump
    TEST_ASSERT_TRUE(p.justDoubleJumped);
    TEST_ASSERT_TRUE(p.vy < 0);
    for (int i = 0; i < 3; ++i) p.step(w, 0, hold);
    const int32_t vyBefore = p.vy;
    p.step(w, 0, press);                       // third press: no effect
    TEST_ASSERT_FALSE(p.justJumped);
    TEST_ASSERT_FALSE(p.justDoubleJumped);
    TEST_ASSERT_EQUAL_INT32(vyBefore + PHYS_GRAVITY, p.vy);
}

void test_deterministic_replay() {
    // Same inputs, same positions every tick.
    TestWorld w;
    w.gapFrom = 10; w.gapTo = 12;
    w.platCol0 = 14; w.platCol1 = 17;
    int32_t ys[2][300];
    for (int run = 0; run < 2; ++run) {
        Player p;
        p.placeOnSurface(80);
        int64_t x = 0;
        for (int t = 0; t < 300; ++t) {
            x += 2 * PHYS_ONE + PHYS_ONE / 3;
            PlayerInput in;
            in.jumpPresses = (t % 37 == 3) + (t % 53 == 20);
            in.jumpHeld = (t % 37) < 9;
            in.slideHeld = (t % 61) > 50;
            p.step(w, (int)(x >> 16), in);
            ys[run][t] = p.y;
        }
    }
    TEST_ASSERT_EQUAL_INT32_ARRAY(ys[0], ys[1], 300);
}

void test_slide_ducks_under_head_height_bird() {
    TestWorld w;
    Player p;
    p.placeOnSurface(80);
    // A bird placed by a chunk in row 3 above 2-deep ground.
    Entity bird = makeEntity(EntityType::Bird, 0, 3);
    PlayerInput slide;
    slide.slideHeld = true;
    p.step(w, 0, slide);
    TEST_ASSERT_TRUE(p.sliding);
    const Box hurtSlide{MIA_BOX_X, p.boxTop(), MIA_BOX_W, p.boxBottom() - p.boxTop()};
    p.step(w, 0, PlayerInput{});
    TEST_ASSERT_FALSE(p.sliding);
    const Box hurtStand{MIA_BOX_X, p.boxTop(), MIA_BOX_W, p.boxBottom() - p.boxTop()};
    for (uint32_t tick = 0; tick < 32; ++tick) {   // whole bob cycle
        TEST_ASSERT_FALSE(hurtSlide.overlaps(bird.box(tick)));
        TEST_ASSERT_TRUE(hurtStand.overlaps(bird.box(tick)));
    }
}

void test_lands_on_one_way_platform() {
    TestWorld w;
    w.platCol0 = 0; w.platCol1 = 3; w.platRow = 3;   // platform surface y = 48
    Player p;
    p.placeOnSurface(80);
    PlayerInput press;
    press.jumpPresses = 1;
    press.jumpHeld = true;
    p.step(w, 0, press);
    PlayerInput hold;
    hold.jumpHeld = true;
    for (int i = 0; i < 40 && !(p.grounded && p.top() + MIA_H == 48); ++i) p.step(w, 0, hold);
    TEST_ASSERT_TRUE(p.grounded);
    TEST_ASSERT_EQUAL(48, p.top() + MIA_H);   // went up through it, landed on top
}

void test_falling_into_pit() {
    TestWorld w;
    w.gapFrom = -10; w.gapTo = 10;
    Player p;
    p.placeOnSurface(80);
    StepResult r = StepResult::Ok;
    for (int i = 0; i < 60 && r == StepResult::Ok; ++i) r = p.step(w, 40, PlayerInput{});
    TEST_ASSERT_EQUAL(StepResult::Fell, r);
}

void test_wall_hit() {
    struct Wall : TestWorld {
        uint8_t tile(int col, int row) const override {
            if (col >= 4 && row >= 3) return kTileSoil;   // 4-high wall
            return TestWorld::tile(col, row);
        }
    } w;
    Player p;
    p.placeOnSurface(80);
    StepResult r = StepResult::Ok;
    int x = 0;
    for (int i = 0; i < 60 && r == StepResult::Ok; ++i) r = p.step(w, x += 2, PlayerInput{});
    TEST_ASSERT_EQUAL(StepResult::WallHit, r);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_short_hop_at_most_half_of_full_jump);
    RUN_TEST(test_double_jump_only_once);
    RUN_TEST(test_deterministic_replay);
    RUN_TEST(test_slide_ducks_under_head_height_bird);
    RUN_TEST(test_lands_on_one_way_platform);
    RUN_TEST(test_falling_into_pit);
    RUN_TEST(test_wall_hit);
    return UNITY_END();
}
