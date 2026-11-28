// Sound output: the synth runs in a FreeRTOS task on core 0 and streams to the
// ESP32's built-in DAC on GPIO 26 through I2S DMA. If that can't start (or
// -DCYD_AUDIO_FORCE_LEDC=1 is set) a single-voice LEDC square wave is used.
#pragma once
#include <stdint.h>
#include "audio/sfx.h"

namespace hal {

class AudioOut {
public:
    void begin(bool muted);
    void play(audio::SfxId id);          // non-blocking
    void setMuted(bool m);
    bool muted() const { return _muted; }
    bool usingFallback() const { return _fallback; }

private:
    static void taskEntry(void* self);
    void taskLoop();
    void* _queue = nullptr;
    volatile bool _muted = false;
    bool _fallback = false;
};

}  // namespace hal
