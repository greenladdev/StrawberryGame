// Mia's Strawberry Adventure - ESP32-2432S028R ("Cheap Yellow Display").
//
// Start-up: panel detection -> display -> storage -> touch -> calibration
// (if needed) -> audio -> LED, then a fixed 30 Hz loop:
//   drain touch events -> InputMapper -> Game::update -> sound/LED -> render.
#include <Arduino.h>
#include <esp_random.h>

#include "assets/assets.h"
#include "assets/chunks.h"
#include "audio/sfx.h"
#include "game/fonts.h"
#include "game/game.h"
#include "game/input.h"
#include "game/persist.h"
#include "game/scene.h"
#include "game/version.h"
#include "gfx/renderer.h"
#include "hal/audio_out.h"
#include "hal/board_pins.h"
#include "hal/display.h"
#include "hal/led.h"
#include "hal/lgfx_presenter.h"
#include "hal/nvs_kv.h"
#include "hal/panel_detect.h"
#include "hal/test_pattern.h"
#include "hal/touch.h"
#include "hal/touch_cal.h"

namespace {

constexpr uint32_t kTickUs = 1000000 / 30;
constexpr int kMaxCatchUpTicks = 2;

hal::CydDisplay display;
hal::LgfxPresenter presenter(display);
gfx::Renderer renderer(presenter);
hal::NvsKeyValue nvs;
mia::PersistentStore* store = nullptr;
hal::Touch touch;
hal::AudioOut audioOut;
hal::Led led;
mia::InputMapper mapper;
mia::Game* game = nullptr;
mia::GameScene* scene = nullptr;

uint32_t hardwareSeed() { return esp_random(); }

void fatal(const char* msg) {
    Serial.println(msg);
    display.fillScreen(TFT_BLACK);
    display.setTextColor(TFT_RED);
    display.setCursor(4, 4);
    display.print(msg);
    for (;;) delay(1000);
}

void handleEvents() {
    using audio::SfxId;
    using mia::GameEvent;
    if (game->muted() != audioOut.muted()) audioOut.setMuted(game->muted());
    for (int i = 0; i < game->eventCount(); ++i) {
        switch (game->event(i)) {
        case GameEvent::Jump: audioOut.play(SfxId::Jump); break;
        case GameEvent::DoubleJump: audioOut.play(SfxId::DoubleJump); break;
        case GameEvent::Land: audioOut.play(SfxId::Land); break;
        case GameEvent::Seed: audioOut.play(SfxId::Seed); break;
        case GameEvent::Strawberry: audioOut.play(SfxId::Strawberry); led.strawberry(); break;
        case GameEvent::Golden: audioOut.play(SfxId::Golden); led.golden(); break;
        case GameEvent::Hit: audioOut.play(SfxId::Hit); led.hit(); break;
        case GameEvent::PitFall: audioOut.play(SfxId::PitFall); led.hit(); break;
        case GameEvent::GameOver: audioOut.play(SfxId::GameOver); break;
        case GameEvent::NewHighScore: audioOut.play(SfxId::NewHighScore); led.newHighScore(); break;
        case GameEvent::MenuTap: audioOut.play(SfxId::MenuTap); break;
        case GameEvent::TitleShown: audioOut.play(SfxId::TitleJingle); break;
        case GameEvent::SettingChange: break;
        }
    }
}

// ---- frame statistics (FPS overlay / serial) ---------------------------------
struct FrameStats {
    uint32_t windowStart = 0, frames = 0, worstUs = 0, over = 0;
    char text[40] = "";
    void add(uint32_t us, uint32_t now) {
        ++frames;
        if (us > worstUs) worstUs = us;
        if (us > kTickUs) ++over;
        if (now - windowStart >= 1000) {
            snprintf(text, sizeof text, "%luFPS %lu.%luMS LATE%lu", (unsigned long)frames,
                     (unsigned long)(worstUs / 1000), (unsigned long)((worstUs / 100) % 10),
                     (unsigned long)over);
            windowStart = now;
            frames = worstUs = over = 0;
        }
    }
} stats;

uint32_t nextTickUs = 0;
uint32_t lastHeapLog = 0;

}  // namespace

void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.printf("\n%s v%s\n", MIA_GAME_TITLE, MIA_GAME_VERSION);
    pinMode(CYD_BOOT_BUTTON, INPUT_PULLUP);
    const bool bootHeld = digitalRead(CYD_BOOT_BUTTON) == LOW;

    const hal::PanelDetectResult det = hal::detectPanel();
    Serial.printf("Panel: %s (%s) RDDID=%08lX RDID4=%08lX\n", hal::panelName(det.type),
                  det.overridden ? "build flag" : det.detected ? "detected" : "fallback",
                  (unsigned long)det.rddid, (unsigned long)det.rdid4);
    if (!det.detected && !det.overridden) Serial.println("WARNING: panel ID not recognised, using ST7789");
    if (!display.begin(det.type)) Serial.println("ERROR: display init failed");

#if defined(CYD_TEST_PATTERN)
    hal::runTestPattern(display, det);
    for (;;) delay(1000);
#endif

    if (!presenter.begin()) fatal("Out of memory for display buffers");

    nvs.begin();
    store = new mia::PersistentStore(nvs);
    if (store->itemsReset()) Serial.printf("Storage: %d item(s) reset after format change\n", store->itemsReset());

    if (!touch.begin()) Serial.println("WARNING: touch controller init failed");
    mia::TouchCalibration cal;
    const bool haveCal = store->loadCalibration(cal);
    const bool needsCal = !haveCal || bootHeld;
    if (!haveCal) cal = mia::TouchCalibration::defaults();

    static const mia::GameAssets kAssets{assets::kChunks, assets::kChunkCount, assets::kChunkNext,
                                         assets::kStartChunk, assets::kSettingPalettes};
    game = new mia::Game(kAssets, *store, hardwareSeed);
    scene = new mia::GameScene(*game);
    game->begin(needsCal);

    if (needsCal) {
        Serial.println(bootHeld ? "BOOT held: recalibrating touch" : "No touch calibration stored");
        cal = hal::runCalibration(renderer, touch);
        store->saveCalibration(cal);
        game->calibrationDone();
    }
    touch.startTask(cal);

    led.begin();
    audioOut.begin(game->muted());
    handleEvents();   // title jingle

    renderer.forceFullRedraw();
    nextTickUs = micros();
    Serial.printf("Ready. Free heap %u bytes\n", (unsigned)ESP.getFreeHeap());
}

void loop() {
    // Wait for the next 30 Hz tick.
    int32_t wait = (int32_t)(nextTickUs - micros());
    if (wait > 0) {
        if (wait > 2000) delay((wait - 1000) / 1000);
        while ((int32_t)(nextTickUs - micros()) > 0) {}
    }
    const uint32_t frameStart = micros();

    // Game logic: catch up at most kMaxCatchUpTicks, then drop time.
    int ticks = 0;
    while ((int32_t)(micros() - nextTickUs) >= 0 && ticks < kMaxCatchUpTicks) {
        mapper.setMode(game->inputMode());
        mia::TouchEvent e;
        while (touch.poll(e)) mapper.onEvent(e);
        game->update(mapper.endTick());
        handleEvents();
        led.tick(millis());
        nextTickUs += kTickUs;
        ++ticks;
    }
    if ((int32_t)(micros() - nextTickUs) > (int32_t)kTickUs) nextTickUs = micros();

    // Render.
    if (game->state() != mia::GameState::Calibrate) {
        scene->prepare();
#if defined(CYD_FPS_OVERLAY)
        renderer.setOverlay(stats.text, &mia::kFontRegular);
#endif
        renderer.renderFrame(*scene);
    }
    stats.add(micros() - frameStart, millis());

    if (millis() - lastHeapLog > 10000) {
        lastHeapLog = millis();
        Serial.printf("[stats] %s heap free %u min %u touch %lu Hz\n", stats.text,
                      (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMinFreeHeap(),
                      (unsigned long)touch.samplesPerSecond());
    }
}
