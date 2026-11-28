#include <unity.h>
#include "audio/sfx.h"
#include "audio/synth.h"

using namespace audio;

void setUp() {}
void tearDown() {}

static int energy(const uint8_t* b, int n) {
    int e = 0;
    for (int i = 0; i < n; ++i) e += b[i] > 128 ? b[i] - 128 : 128 - b[i];
    return e;
}

void test_silence_when_idle() {
    Synth s;
    uint8_t buf[256];
    s.render(buf, 256);
    TEST_ASSERT_EQUAL(0, energy(buf, 256));
    TEST_ASSERT_FALSE(s.busy());
}

void test_effect_plays_and_ends() {
    Synth s;
    s.play(sfx(SfxId::Jump));
    TEST_ASSERT_TRUE(s.busy());
    static uint8_t buf[kSampleRate];   // 1 s
    s.render(buf, 160);                // first 10 ms
    TEST_ASSERT_GREATER_THAN(0, energy(buf, 160));
    s.render(buf, kSampleRate);
    TEST_ASSERT_FALSE(s.busy());
}

void test_overlapping_effects_on_different_voices() {
    Synth s;
    s.play(sfx(SfxId::Jump));        // voice 0
    s.play(sfx(SfxId::Strawberry));  // voice 1
    uint8_t a[400], b[400], both[400];
    Synth j, p;
    j.play(sfx(SfxId::Jump));
    p.play(sfx(SfxId::Strawberry));
    j.render(a, 400);
    p.render(b, 400);
    s.render(both, 400);
    TEST_ASSERT_GREATER_THAN(energy(a, 400), energy(both, 400));
    TEST_ASSERT_GREATER_THAN(energy(b, 400), energy(both, 400));
}

void test_priority_on_same_voice() {
    Synth s;
    s.play(sfx(SfxId::Hit));    // voice 2, priority 6
    s.play(sfx(SfxId::Land));   // voice 2, priority 1: ignored
    uint8_t buf[16000];
    s.render(buf, 16000 * 150 / 1000);
    TEST_ASSERT_TRUE(s.busy());   // hit (180 ms) still playing at 150 ms
}

void test_title_jingle_at_most_5s() {
    TEST_ASSERT_LESS_OR_EQUAL(5000, sfxDurationMs(SfxId::TitleJingle));
    for (int i = 0; i < (int)SfxId::Count; ++i) {
        if ((SfxId)i == SfxId::TitleJingle) continue;
        TEST_ASSERT_LESS_OR_EQUAL(1000, sfxDurationMs((SfxId)i));
    }
}

void test_dominant_frequency_for_fallback() {
    Synth s;
    s.play(sfx(SfxId::Seed));
    TEST_ASSERT_EQUAL(1319, s.dominantFreq());
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_silence_when_idle);
    RUN_TEST(test_effect_plays_and_ends);
    RUN_TEST(test_overlapping_effects_on_different_voices);
    RUN_TEST(test_priority_on_same_voice);
    RUN_TEST(test_title_jingle_at_most_5s);
    RUN_TEST(test_dominant_frequency_for_fallback);
    return UNITY_END();
}
