#include "audio_out.h"

#include <Arduino.h>
#include <driver/i2s.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "board_pins.h"

namespace hal {
namespace {

constexpr int kChunk = 128;          // samples per write (8 ms)
constexpr int kLedcChannel = 6;
constexpr uint8_t kStopAll = 0xFF;

bool startI2sDac() {
    i2s_config_t cfg = {};
    cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_DAC_BUILT_IN);
    cfg.sample_rate = audio::kSampleRate;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_MSB;
    cfg.intr_alloc_flags = 0;
    cfg.dma_buf_count = 4;
    cfg.dma_buf_len = kChunk;
    cfg.use_apll = false;
    if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;
    // DAC2 (GPIO 26) is the I2S "left" channel in built-in DAC mode.
    if (i2s_set_dac_mode(I2S_DAC_CHANNEL_LEFT_EN) != ESP_OK) {
        i2s_driver_uninstall(I2S_NUM_0);
        return false;
    }
    i2s_zero_dma_buffer(I2S_NUM_0);
    return true;
}

}  // namespace

void AudioOut::begin(bool muted) {
    _muted = muted;
    _queue = xQueueCreate(16, sizeof(uint8_t));
#if defined(CYD_AUDIO_FORCE_LEDC)
    _fallback = true;
#else
    _fallback = !startI2sDac();
#endif
    if (_fallback) {
        Serial.println("WARNING: I2S DAC audio unavailable, using single-voice LEDC fallback");
        ledcSetup(kLedcChannel, 2000, 8);
        ledcAttachPin(CYD_AUDIO_PIN, kLedcChannel);
        ledcWrite(kLedcChannel, 0);
    }
    xTaskCreatePinnedToCore(&AudioOut::taskEntry, "audio", 3072, this, 4, nullptr, 0);
}

void AudioOut::play(audio::SfxId id) {
    if (_muted || !_queue) return;
    const uint8_t v = (uint8_t)id;
    xQueueSend(static_cast<QueueHandle_t>(_queue), &v, 0);   // drop if full
}

void AudioOut::setMuted(bool m) {
    _muted = m;
    if (m && _queue) {
        const uint8_t v = kStopAll;
        xQueueSend(static_cast<QueueHandle_t>(_queue), &v, 0);
    }
}

void AudioOut::taskEntry(void* self) { static_cast<AudioOut*>(self)->taskLoop(); }

void AudioOut::taskLoop() {
    audio::Synth synth;
    uint8_t mono[kChunk];
    uint16_t stereo[kChunk * 2];
    uint16_t lastTone = 0;
    for (;;) {
        uint8_t cmd;
        while (xQueueReceive(static_cast<QueueHandle_t>(_queue), &cmd, 0) == pdTRUE) {
            if (cmd == kStopAll) synth.stopAll();
            else if (cmd < (uint8_t)audio::SfxId::Count) synth.play(audio::sfx((audio::SfxId)cmd));
        }
        if (_fallback) {
            synth.render(mono, kChunk);   // advances the sequences in real time
            const uint16_t f = _muted ? 0 : synth.dominantFreq();
            if (f != lastTone) {
                if (f) { ledcWriteTone(kLedcChannel, f); ledcWrite(kLedcChannel, 128); }
                else ledcWrite(kLedcChannel, 0);
                lastTone = f;
            }
            vTaskDelay(pdMS_TO_TICKS(kChunk * 1000 / audio::kSampleRate));
            continue;
        }
        if (!synth.busy()) {
            // Idle: keep the DAC at mid-level and sleep a little.
            memset(mono, 128, sizeof mono);
        } else {
            synth.render(mono, kChunk);
        }
        for (int i = 0; i < kChunk; ++i) {
            const uint16_t s = (uint16_t)mono[i] << 8;
            stereo[2 * i] = s;
            stereo[2 * i + 1] = s;
        }
        size_t written;
        i2s_write(I2S_NUM_0, stereo, sizeof stereo, &written, portMAX_DELAY);   // paces the loop
    }
}

}  // namespace hal
