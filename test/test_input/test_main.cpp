#include <unity.h>
#include "game/calibration.h"
#include "game/input.h"
#include "game/touch_filter.h"

using namespace mia;

void setUp() {}
void tearDown() {}

// Identity-ish calibration: raw == logical.
static TouchCalibration identity() {
    TouchCalibration c{};
    c.ax = 65536; c.by = 65536;
    return c;
}

static TouchEvent ev(TouchEventType t, int x, int y, uint32_t ms) {
    return TouchEvent{t, (int16_t)x, (int16_t)y, ms};
}

// ---- mapping -------------------------------------------------------------------
void test_jump_fires_on_touch_down() {
    InputMapper m;
    m.setMode(InputMode::Play);
    m.onEvent(ev(TouchEventType::Down, 120, 40, 0));
    InputFrame f = m.endTick();
    TEST_ASSERT_EQUAL(1, f.jumpPresses);
    TEST_ASSERT_TRUE(f.jumpHeld);
    TEST_ASSERT_FALSE(f.jumpReleased);
    f = m.endTick();                       // still held next tick, no new press
    TEST_ASSERT_EQUAL(0, f.jumpPresses);
    TEST_ASSERT_TRUE(f.jumpHeld);
    m.onEvent(ev(TouchEventType::Up, 120, 40, 300));
    f = m.endTick();
    TEST_ASSERT_TRUE(f.jumpReleased);
    TEST_ASSERT_FALSE(f.jumpHeld);
}

void test_slide_held_for_whole_duration() {
    InputMapper m;
    m.setMode(InputMode::Play);
    m.onEvent(ev(TouchEventType::Down, 20, 100, 0));
    for (int tick = 0; tick < 30; ++tick) {   // 1 s at 30 Hz
        InputFrame f = m.endTick();
        TEST_ASSERT_TRUE(f.slideHeld);
        TEST_ASSERT_EQUAL(0, f.jumpPresses);
    }
    m.onEvent(ev(TouchEventType::Up, 20, 100, 1000));
    TEST_ASSERT_FALSE(m.endTick().slideHeld);
}

void test_finger_drift_keeps_starting_zone() {
    InputMapper m;
    m.setMode(InputMode::Play);
    m.onEvent(ev(TouchEventType::Down, 20, 100, 0));
    m.onEvent(ev(TouchEventType::Move, 130, 30, 50));   // into the jump zone
    InputFrame f = m.endTick();
    TEST_ASSERT_TRUE(f.slideHeld);
    TEST_ASSERT_EQUAL(0, f.jumpPresses);
    TEST_ASSERT_FALSE(f.jumpHeld);
}

void test_pause_icon_does_not_jump() {
    InputMapper m;
    m.setMode(InputMode::Play);
    m.onEvent(ev(TouchEventType::Down, 150, 5, 0));
    InputFrame f = m.endTick();
    TEST_ASSERT_TRUE(f.pausePressed);
    TEST_ASSERT_EQUAL(0, f.jumpPresses);
}

void test_quick_tap_press_and_release_same_tick() {
    InputMapper m;
    m.setMode(InputMode::Play);
    m.onEvent(ev(TouchEventType::Down, 120, 40, 0));
    m.onEvent(ev(TouchEventType::Up, 120, 40, 20));
    InputFrame f = m.endTick();
    TEST_ASSERT_EQUAL(1, f.jumpPresses);
    TEST_ASSERT_TRUE(f.jumpReleased);
    TEST_ASSERT_FALSE(f.jumpHeld);
}

// ---- menu taps -----------------------------------------------------------------
void test_menu_tap_inside_button() {
    InputMapper m;
    m.setMode(InputMode::Menu);
    const Rect start{50, 70, 60, 20};
    m.onEvent(ev(TouchEventType::Down, 60, 75, 0));
    m.onEvent(ev(TouchEventType::Up, 62, 76, 150));
    TEST_ASSERT_TRUE(m.endTick().tapped(start));
}

void test_cancelled_press_slides_off_button() {
    InputMapper m;
    m.setMode(InputMode::Menu);
    const Rect start{50, 70, 60, 20};
    m.onEvent(ev(TouchEventType::Down, 60, 75, 0));
    m.onEvent(ev(TouchEventType::Up, 10, 10, 150));
    TEST_ASSERT_FALSE(m.endTick().tapped(start));
}

void test_slow_press_is_not_a_tap() {
    InputMapper m;
    m.setMode(InputMode::Menu);
    const Rect start{50, 70, 60, 20};
    m.onEvent(ev(TouchEventType::Down, 60, 75, 0));
    m.onEvent(ev(TouchEventType::Up, 60, 75, 900));
    TEST_ASSERT_FALSE(m.endTick().tapped(start));
}

// ---- filter / debounce --------------------------------------------------------------
void test_bounced_contact_is_one_touch() {
    TouchFilter f(identity(), 100);
    TouchEvent out[2];
    int downs = 0, ups = 0;
    auto feed = [&](bool c, uint32_t ms) {
        int n = f.sample(c, 80, 60, c ? 500 : 0, ms, out);
        for (int i = 0; i < n; ++i) {
            if (out[i].type == TouchEventType::Down) ++downs;
            if (out[i].type == TouchEventType::Up) ++ups;
        }
    };
    for (uint32_t t = 0; t < 100; t += 8) feed(true, t);       // press
    for (uint32_t t = 100; t < 140; t += 8) feed(false, t);    // 40 ms bounce
    for (uint32_t t = 140; t < 300; t += 8) feed(true, t);     // contact again
    TEST_ASSERT_EQUAL(1, downs);
    TEST_ASSERT_EQUAL(0, ups);
    for (uint32_t t = 300; t < 400; t += 8) feed(false, t);    // real release
    TEST_ASSERT_EQUAL(1, downs);
    TEST_ASSERT_EQUAL(1, ups);
}

void test_light_contact_ignored() {
    TouchFilter f(identity(), 300);
    TouchEvent out[2];
    int total = 0;
    for (uint32_t t = 0; t < 200; t += 8) total += f.sample(true, 80, 60, 100, t, out);
    TEST_ASSERT_EQUAL(0, total);
}

void test_down_reported_immediately() {
    TouchFilter f(identity(), 100);
    TouchEvent out[2];
    int n = f.sample(true, 80, 60, 500, 0, out);
    TEST_ASSERT_EQUAL(1, n);
    TEST_ASSERT_EQUAL(TouchEventType::Down, out[0].type);
    TEST_ASSERT_EQUAL(80, out[0].x);
}

void test_median_rejects_spike() {
    TouchFilter f(identity(), 100);
    TouchEvent out[2];
    f.sample(true, 80, 60, 500, 0, out);
    f.sample(true, 80, 60, 500, 8, out);
    f.sample(true, 80, 60, 500, 16, out);
    int n = f.sample(true, 150, 5, 500, 24, out);   // single noisy sample
    TEST_ASSERT_EQUAL(0, n);                         // median still (80,60): no move
}

// ---- calibration ---------------------------------------------------------------------
void test_calibration_fit_handles_swapped_mirrored_axes() {
    // Raw x runs along screen y (inverted), raw y along screen x.
    Point raw[4], logical[4];
    for (int i = 0; i < 4; ++i) {
        logical[i] = kCalTargets[i];
        raw[i].x = (int16_t)(3800 - logical[i].y * 30);
        raw[i].y = (int16_t)(300 + logical[i].x * 21);
    }
    TouchCalibration c;
    TEST_ASSERT_TRUE(TouchCalibration::solve(raw, logical, 4, c));
    // Centre of an 8x8 target must land inside it.
    const Point centre = c.map(3800 - 60 * 30, 300 + 80 * 21);
    TEST_ASSERT_INT_WITHIN(1, 80, centre.x);
    TEST_ASSERT_INT_WITHIN(1, 60, centre.y);
}

void test_calibration_rejects_degenerate_input() {
    Point raw[4] = {{1000, 1000}, {1000, 1000}, {1000, 1000}, {1000, 1000}};
    Point logical[4] = {kCalTargets[0], kCalTargets[1], kCalTargets[2], kCalTargets[3]};
    TouchCalibration c;
    TEST_ASSERT_FALSE(TouchCalibration::solve(raw, logical, 4, c));
}

void test_default_calibration_in_range() {
    TouchCalibration c = TouchCalibration::defaults();
    Point a = c.map(200, 240), b = c.map(3700, 3800);
    TEST_ASSERT_INT_WITHIN(1, 0, a.x);
    TEST_ASSERT_INT_WITHIN(1, 0, a.y);
    TEST_ASSERT_INT_WITHIN(1, 160, b.x);
    TEST_ASSERT_INT_WITHIN(1, 120, b.y);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_jump_fires_on_touch_down);
    RUN_TEST(test_slide_held_for_whole_duration);
    RUN_TEST(test_finger_drift_keeps_starting_zone);
    RUN_TEST(test_pause_icon_does_not_jump);
    RUN_TEST(test_quick_tap_press_and_release_same_tick);
    RUN_TEST(test_menu_tap_inside_button);
    RUN_TEST(test_cancelled_press_slides_off_button);
    RUN_TEST(test_slow_press_is_not_a_tap);
    RUN_TEST(test_bounced_contact_is_one_touch);
    RUN_TEST(test_light_contact_ignored);
    RUN_TEST(test_down_reported_immediately);
    RUN_TEST(test_median_rejects_spike);
    RUN_TEST(test_calibration_fit_handles_swapped_mirrored_axes);
    RUN_TEST(test_calibration_rejects_degenerate_input);
    RUN_TEST(test_default_calibration_in_range);
    return UNITY_END();
}
