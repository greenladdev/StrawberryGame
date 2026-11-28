#include "panel_detect.h"

#include <Arduino.h>
#include "board_pins.h"

namespace hal {
namespace {

// Slow, mode-0 bit-banged SPI (~250kHz). The panel shifts data out on the
// falling edge; we sample after the rising edge.
inline void clkDelay() { delayMicroseconds(2); }

void writeByte(uint8_t v) {
    for (int i = 7; i >= 0; --i) {
        digitalWrite(CYD_TFT_SCLK, LOW);
        digitalWrite(CYD_TFT_MOSI, (v >> i) & 1);
        clkDelay();
        digitalWrite(CYD_TFT_SCLK, HIGH);
        clkDelay();
    }
    digitalWrite(CYD_TFT_SCLK, LOW);
}

uint32_t readBits(int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; ++i) {
        digitalWrite(CYD_TFT_SCLK, LOW);
        clkDelay();
        digitalWrite(CYD_TFT_SCLK, HIGH);
        v = (v << 1) | (digitalRead(CYD_TFT_MISO) & 1);
        clkDelay();
    }
    digitalWrite(CYD_TFT_SCLK, LOW);
    return v;
}

void command(uint8_t cmd) {
    digitalWrite(CYD_TFT_CS, LOW);
    digitalWrite(CYD_TFT_DC, LOW);
    writeByte(cmd);
    digitalWrite(CYD_TFT_DC, HIGH);
}

void endTransaction() {
    digitalWrite(CYD_TFT_CS, HIGH);
    delayMicroseconds(10);
}

uint32_t readRegister(uint8_t cmd) {
    command(cmd);
    pinMode(CYD_TFT_MOSI, INPUT);   // release MOSI during the read phase
    uint32_t v = readBits(32);      // covers dummy bits/bytes plus the ID
    pinMode(CYD_TFT_MOSI, OUTPUT);
    endTransaction();
    return v;
}

// True if `pattern` (width `bits`) appears anywhere in the 32-bit window.
// This makes detection robust to the panel's dummy-cycle count.
bool containsPattern(uint32_t window, uint32_t pattern, int bits) {
    const uint32_t mask = (bits >= 32) ? 0xFFFFFFFFu : ((1u << bits) - 1u);
    for (int shift = 0; shift <= 32 - bits; ++shift) {
        if (((window >> shift) & mask) == pattern) return true;
    }
    return false;
}

}  // namespace

const char* panelName(PanelType t) {
    return t == PanelType::ILI9341 ? "ILI9341" : "ST7789";
}

PanelDetectResult detectPanel() {
    PanelDetectResult r{PanelType::ST7789, false, false, 0, 0};

#if defined(CYD_PANEL)
    r.overridden = true;
    // CYD_PANEL may be given as ILI9341 or ST7789 (bare tokens).
    #define CYD_PANEL_ILI9341 1
    #define CYD_PANEL_ST7789  2
    #define CYD_PANEL_PASTE2(a, b) a##b
    #define CYD_PANEL_PASTE(a, b) CYD_PANEL_PASTE2(a, b)
    #if CYD_PANEL_PASTE(CYD_PANEL_, CYD_PANEL) == CYD_PANEL_ILI9341
    r.type = PanelType::ILI9341;
    #else
    r.type = PanelType::ST7789;
    #endif
    return r;
#endif

    pinMode(CYD_TFT_CS, OUTPUT);
    pinMode(CYD_TFT_DC, OUTPUT);
    pinMode(CYD_TFT_SCLK, OUTPUT);
    pinMode(CYD_TFT_MOSI, OUTPUT);
    pinMode(CYD_TFT_MISO, INPUT_PULLUP);
    digitalWrite(CYD_TFT_CS, HIGH);
    digitalWrite(CYD_TFT_SCLK, LOW);

    // Software reset so the controller is in a known state (RST is tied to EN).
    command(0x01);
    endTransaction();
    delay(130);

    r.rddid = readRegister(0x04);   // ST7789: 0x85 0x85 0x52
    r.rdid4 = readRegister(0xD3);   // ILI9341: (dummy) 0x00 0x93 0x41

    if (containsPattern(r.rddid, 0x858552u, 24)) {
        r.type = PanelType::ST7789;
        r.detected = true;
    } else if (containsPattern(r.rdid4, 0x9341u, 16)) {
        r.type = PanelType::ILI9341;
        r.detected = true;
    } else {
        r.type = PanelType::ST7789;   // primary dev board is the 2USB / ST7789
        r.detected = false;
    }

    // Hand the pins back in a neutral state for the SPI peripheral.
    pinMode(CYD_TFT_MISO, INPUT);
    return r;
}

}  // namespace hal
