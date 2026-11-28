#include <unity.h>
#include <map>
#include <string>
#include <vector>

#include "assets/assets.h"
#include "assets/chunks.h"
#include "game/game.h"
#include "game/persist.h"

using namespace mia;

void setUp() {}
void tearDown() {}

struct FakeKV : KeyValue {
    bool available = true;
    std::map<std::string, uint32_t> u32;
    std::map<std::string, std::vector<uint8_t>> bytes;
    int writes = 0;
    bool ok() const override { return available; }
    bool getU32(const char* k, uint32_t& o) override {
        auto it = u32.find(k);
        if (it == u32.end()) return false;
        o = it->second;
        return true;
    }
    void putU32(const char* k, uint32_t v) override { u32[k] = v; ++writes; }
    bool getBytes(const char* k, void* o, size_t n) override {
        auto it = bytes.find(k);
        if (it == bytes.end() || it->second.size() != n) return false;
        memcpy(o, it->second.data(), n);
        return true;
    }
    void putBytes(const char* k, const void* d, size_t n) override {
        bytes[k].assign((const uint8_t*)d, (const uint8_t*)d + n);
        ++writes;
    }
    void remove(const char* k) override { u32.erase(k); bytes.erase(k); }
};

void test_fresh_device_defaults() {
    FakeKV kv;
    PersistentStore s(kv);
    TEST_ASSERT_EQUAL_UINT32(0, s.loadHighScore());
    TEST_ASSERT_FALSE(s.loadMuted());
    TouchCalibration c;
    TEST_ASSERT_FALSE(s.loadCalibration(c));
}

void test_values_survive_restart() {
    FakeKV kv;
    {
        PersistentStore s(kv);
        s.saveHighScore(4200);
        s.saveMuted(true);
        TouchCalibration c = TouchCalibration::defaults();
        c.cx += 7;
        s.saveCalibration(c);
    }
    PersistentStore s2(kv);   // "power cycle"
    TEST_ASSERT_EQUAL_UINT32(4200, s2.loadHighScore());
    TEST_ASSERT_TRUE(s2.loadMuted());
    TouchCalibration c;
    TEST_ASSERT_TRUE(s2.loadCalibration(c));
    TEST_ASSERT_EQUAL_INT32(TouchCalibration::defaults().cx + 7, c.cx);
    TEST_ASSERT_EQUAL(0, s2.itemsReset());
}

void test_calibration_format_change_keeps_high_score() {
    FakeKV kv;
    {
        PersistentStore s(kv);
        s.saveHighScore(999);
        s.saveCalibration(TouchCalibration::defaults());
    }
    kv.u32["cal_v"] = kCalibrationFormat + 1;   // stored by an "older" firmware
    PersistentStore s2(kv);
    TouchCalibration c;
    TEST_ASSERT_FALSE(s2.loadCalibration(c));   // => calibration runs again
    TEST_ASSERT_EQUAL_UINT32(999, s2.loadHighScore());
    TEST_ASSERT_EQUAL(1, s2.itemsReset());
}

void test_unavailable_storage_uses_defaults_without_crashing() {
    FakeKV kv;
    kv.available = false;
    PersistentStore s(kv);
    TEST_ASSERT_FALSE(s.available());
    TEST_ASSERT_EQUAL_UINT32(0, s.loadHighScore());
    s.saveHighScore(10);   // kept in RAM for this session only
    TEST_ASSERT_EQUAL_UINT32(10, s.loadHighScore());
    TEST_ASSERT_EQUAL(0, kv.writes);
}

static uint32_t seed1() { return 1; }

void test_game_writes_hi_only_at_game_over() {
    FakeKV kv;
    PersistentStore s(kv);
    const int baseline = kv.writes;
    Game g(GameAssets{assets::kChunks, assets::kChunkCount, assets::kChunkNext,
                      assets::kStartChunk, assets::kSettingPalettes},
           s, seed1);
    g.begin(false);
    g.startRun();
    int writesDuringPlay = 0;
    for (int i = 0; i < 30 * 600 && g.state() == GameState::Playing; ++i) {
        g.update(InputFrame{});
        if (g.state() == GameState::Playing) writesDuringPlay = kv.writes - baseline;
    }
    TEST_ASSERT_EQUAL(GameState::GameOver, g.state());
    TEST_ASSERT_EQUAL(0, writesDuringPlay);
    TEST_ASSERT_EQUAL(1, kv.writes - baseline);
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_fresh_device_defaults);
    RUN_TEST(test_values_survive_restart);
    RUN_TEST(test_calibration_format_change_keeps_high_score);
    RUN_TEST(test_unavailable_storage_uses_defaults_without_crashing);
    RUN_TEST(test_game_writes_hi_only_at_game_over);
    return UNITY_END();
}
