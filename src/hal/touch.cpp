#include "touch.h"

#define LGFX_USE_V1
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "board_pins.h"

namespace hal {
namespace {

lgfx::Touch_XPT2046 g_xpt;
constexpr uint32_t kSampleIntervalMs = 8;   // ~120 Hz
constexpr int kQueueLen = 32;

}  // namespace

bool Touch::begin() {
    auto cfg = g_xpt.config();
    cfg.spi_host = VSPI_HOST;
    cfg.freq = CYD_TOUCH_SPI_HZ;
    cfg.pin_sclk = CYD_TOUCH_SCLK;
    cfg.pin_mosi = CYD_TOUCH_MOSI;
    cfg.pin_miso = CYD_TOUCH_MISO;
    cfg.pin_cs = CYD_TOUCH_CS;
    cfg.pin_int = -1;           // we read IRQ ourselves
    cfg.bus_shared = false;
    cfg.offset_rotation = 0;
    // Raw range: we do our own calibration, so ask for the full 12-bit span.
    cfg.x_min = 0; cfg.x_max = 4095;
    cfg.y_min = 0; cfg.y_max = 4095;
    g_xpt.config(cfg);
    pinMode(CYD_TOUCH_IRQ, INPUT);
    return g_xpt.init();
}

RawTouch Touch::readRaw() {
    RawTouch r{false, 0, 0, 0};
    if (digitalRead(CYD_TOUCH_IRQ) == HIGH) return r;   // not touched: skip SPI
    lgfx::touch_point_t tp;
    if (g_xpt.getTouchRaw(&tp, 1)) {
        r.contact = true;
        r.x = tp.x;
        r.y = tp.y;
        r.z = tp.size;
    }
    return r;
}

void Touch::startTask(const mia::TouchCalibration& cal) {
    _pendingCal = cal;
    _calDirty = true;
    _queue = xQueueCreate(kQueueLen, sizeof(mia::TouchEvent));
    xTaskCreatePinnedToCore(&Touch::taskEntry, "touch", 4096, this, 3, nullptr, 0);
}

void Touch::setCalibration(const mia::TouchCalibration& cal) {
    _pendingCal = cal;
    _calDirty = true;
}

bool Touch::poll(mia::TouchEvent& e) {
    return _queue && xQueueReceive(static_cast<QueueHandle_t>(_queue), &e, 0) == pdTRUE;
}

void Touch::taskEntry(void* self) { static_cast<Touch*>(self)->taskLoop(); }

void Touch::taskLoop() {
    mia::TouchFilter filter(_pendingCal, 1);   // LovyanGFX already applies a pressure gate
    TickType_t wake = xTaskGetTickCount();
    uint32_t count = 0, windowStart = millis();
    for (;;) {
        if (_calDirty) {
            filter.setCalibration(_pendingCal);
            _calDirty = false;
        }
        const RawTouch r = readRaw();
        mia::TouchEvent ev[2];
        const int n = filter.sample(r.contact, r.x, r.y, r.contact ? r.z + 1 : 0, millis(), ev);
        for (int i = 0; i < n; ++i) {
            xQueueSend(static_cast<QueueHandle_t>(_queue), &ev[i], 0);   // drop if full
        }
        ++count;
        if (millis() - windowStart >= 1000) {
            _rate = count;
            count = 0;
            windowStart = millis();
        }
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(kSampleIntervalMs));
    }
}

}  // namespace hal
