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

void test_vine_must_be_slid_under() {
    TestWorld w;
    Player p;
    p.placeOnSurface(80);
    // A vine placed by a chunk in row 4, directly above 2-deep ground.
    const Entity vine = makeEntity(EntityType::Vine, 0, 4);
    PlayerInput slide;
    slide.slideHeld = true;
    p.step(w, 0, slide);
    const Box hurtSlide{MIA_BOX_X, p.boxTop(), MIA_BOX_W, p.boxBottom() - p.boxTop()};
    TEST_ASSERT_FALSE(hurtSlide.overlaps(vine.box(0)));
    p.step(w, 0, PlayerInput{});
    const Box hurtStand{MIA_BOX_X, p.boxTop(), MIA_BOX_W, p.boxBottom() - p.boxTop()};
    TEST_ASSERT_TRUE(hurtStand.overlaps(vine.box(0)));
    // Jumping doesn't help: the vine hangs from above the highest double jump.
    PlayerInput jump;
    jump.jumpPresses = 1;
    jump.jumpHeld = true;
    int highestTop = p.boxTop();
    for (int t = 0; t < 60; ++t) {
        jump.jumpPresses = (t == 0 || t == 10) ? 1 : 0;
        p.step(w, 0, jump);
        if (p.boxTop() < highestTop) highestTop = p.boxTop();
        const Box hurt{MIA_BOX_X, p.boxTop(), MIA_BOX_W, p.boxBottom() - p.boxTop()};
        TEST_ASSERT_TRUE(hurt.overlaps(vine.box(0)));
    }
    TEST_ASSERT_TRUE(highestTop < 0);   // the jump really did go high
}

static Box hurtBox(const Player& p, int x = 0) {
    return Box{x + MIA_BOX_X, p.boxTop(), MIA_BOX_W, p.boxBottom() - p.boxTop()};
}

void test_insects_wait_for_trigger_then_move() {
    // Beetle in col 20 (home x 320) on 2-deep ground, Mia approaching.
    Entity b = makeEntity(EntityType::Beetle, 20, 4);
    moveInsect(b, 320 - ENT_MOVE_TRIGGER - 1);   // just out of range
    TEST_ASSERT_EQUAL(-1, b.moveT);
    TEST_ASSERT_EQUAL(320, b.x);
    moveInsect(b, 320 - ENT_MOVE_TRIGGER);       // in range: starts now
    TEST_ASSERT_EQUAL(0, b.moveT);
    TEST_ASSERT_EQUAL(320, b.x);
    for (int t = 1; t <= 10; ++t) moveInsect(b, 0);   // keeps going regardless of Mia
    TEST_ASSERT_EQUAL(320 - (10 * ENT_BEETLE_VX >> 16), b.x);
    for (int t = 0; t < 1000; ++t) moveInsect(b, 0);
    TEST_ASSERT_EQUAL(320 - ENT_BEETLE_RANGE, b.x);   // stops at its range

    Entity d = makeEntity(EntityType::Dragonfly, 20, 3);
    for (int t = 0; t < 1000; ++t) moveInsect(d, 320);
    TEST_ASSERT_EQUAL(320 - ENT_DRAGONFLY_RANGE, d.x);
}

void test_beetle_is_jumped_not_slid() {
    TestWorld w;
    Player p;
    p.placeOnSurface(80);
    const Entity b = makeEntity(EntityType::Beetle, 0, 4);
    PlayerInput slide;
    slide.slideHeld = true;
    p.step(w, 0, slide);
    TEST_ASSERT_TRUE(hurtBox(p).overlaps(b.box(0)));
}

void test_dragonfly_slid_under() {
    TestWorld w;
    Player p;
    p.placeOnSurface(80);
    const Entity d = makeEntity(EntityType::Dragonfly, 0, 3);   // two rows above ground
    PlayerInput slide;
    slide.slideHeld = true;
    p.step(w, 0, slide);
    TEST_ASSERT_FALSE(hurtBox(p).overlaps(d.box(0)));
    p.step(w, 0, PlayerInput{});
    TEST_ASSERT_TRUE(hurtBox(p).overlaps(d.box(0)));
}

void test_bee_bobs_between_ground_and_over_head() {
    TEST_ASSERT_EQUAL(0, beeRise(0));
    TEST_ASSERT_EQUAL(0, beeRise(ENT_BEE_DWELL));
    TEST_ASSERT_EQUAL(ENT_BEE_RISE, beeRise(ENT_BEE_PERIOD / 2));
    TEST_ASSERT_EQUAL(ENT_BEE_RISE, beeRise(ENT_BEE_PERIOD / 2 - ENT_BEE_DWELL));
    TEST_ASSERT_EQUAL(0, beeRise(ENT_BEE_PERIOD));
    for (int t = 1; t <= ENT_BEE_PERIOD / 2; ++t) TEST_ASSERT_TRUE(beeRise(t) >= beeRise(t - 1));

    TestWorld w;
    Player stand, slid;
    stand.placeOnSurface(80);
    slid.placeOnSurface(80);
    PlayerInput slide;
    slide.slideHeld = true;
    stand.step(w, 0, PlayerInput{});
    slid.step(w, 0, slide);
    Entity bee = makeEntity(EntityType::Bee, 0, 4);
    bee.moveT = -1;
    moveInsect(bee, 0);   // t = 0: at its lowest, even a slide hits it
    TEST_ASSERT_TRUE(hurtBox(slid).overlaps(bee.box(0)));
    while (bee.moveT < ENT_BEE_PERIOD / 2) moveInsect(bee, 0);   // at its highest
    TEST_ASSERT_FALSE(hurtBox(stand).overlaps(bee.box(0)));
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
    RUN_TEST(test_vine_must_be_slid_under);
    RUN_TEST(test_insects_wait_for_trigger_then_move);
    RUN_TEST(test_beetle_is_jumped_not_slid);
    RUN_TEST(test_dragonfly_slid_under);
    RUN_TEST(test_bee_bobs_between_ground_and_over_head);
    RUN_TEST(test_lands_on_one_way_platform);
    RUN_TEST(test_falling_into_pit);
    RUN_TEST(test_wall_hit);
    return UNITY_END();
}
