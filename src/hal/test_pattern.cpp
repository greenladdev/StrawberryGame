// Hardware bring-up modes (tasks 2.3 / 2.5). Built only with -DCYD_TEST_PATTERN=1.
//
//  Phase 1 (10 s): static colour test pattern + detected panel info.
//  Phase 2: SPI clock sweep. For each clock, full frames are pushed for 15 s
//           with DMA from two 320x40 strip buffers (the real renderer's path)
//           and the achieved FPS is shown. Watch for corrupted / shifted /
//           noisy pixels at each step. Results also go to the serial console.
#if defined(CYD_TEST_PATTERN)

#include "test_pattern.h"
#include <Arduino.h>
#include "board_pins.h"

namespace hal {
namespace {

void drawPattern(CydDisplay& d, const PanelDetectResult& det) {
    const int W = d.width(), H = d.height();
    d.fillScreen(TFT_BLACK);

    // Colour bars: red, green, blue, white, plus a grey ramp.
    const uint16_t bars[] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_WHITE,
                             TFT_YELLOW, TFT_CYAN, TFT_MAGENTA, TFT_BLACK};
    const int barW = W / 8;
    for (int i = 0; i < 8; ++i) d.fillRect(i * barW, 40, barW, 100, bars[i]);
    for (int x = 0; x < W; ++x) {
        uint8_t g = x * 255 / (W - 1);
        d.drawFastVLine(x, 140, 30, d.color565(g, g, g));
    }

    // Border and corner markers, to check orientation and mirroring.
    d.drawRect(0, 0, W, H, TFT_WHITE);
    d.setTextColor(TFT_WHITE, TFT_BLACK);
    d.setTextSize(2);
    d.setCursor(4, 4);               d.print("TL");
    d.setCursor(W - 28, 4);          d.print("TR");
    d.setCursor(4, H - 20);          d.print("BL");
    d.setCursor(W - 28, H - 20);     d.print("BR");

    d.setTextSize(1);
    d.setCursor(40, 6);
    d.printf("Panel: %s (%s)", panelName(det.type),
             det.overridden ? "build flag" : det.detected ? "detected" : "FALLBACK");
    d.setCursor(40, 18);
    d.printf("RDDID %08lX  RDID4 %08lX", (unsigned long)det.rddid, (unsigned long)det.rdid4);
    d.setCursor(4, 180);
    d.print("Bars: R G B W Y C M K. Text upright & TL top-left?");
    d.setCursor(4, 192);
    d.printf("Rotation %d. SPI sweep starts in 10s...", d.getRotation());
}

void runSweep(CydDisplay& d) {
    static const uint32_t clocks[] = {40000000, 55000000, 60000000, 80000000};
    const int W = d.width(), H = d.height();
    const int STRIP_H = 40;
    uint16_t* buf[2];
    for (auto& b : buf) b = (uint16_t*)heap_caps_malloc(W * STRIP_H * 2, MALLOC_CAP_DMA);
    if (!buf[0] || !buf[1]) { Serial.println("sweep: DMA alloc failed"); return; }

    for (uint32_t hz : clocks) {
        d.setSpiClock(hz);
        Serial.printf("\n--- SPI %lu MHz ---\n", (unsigned long)(hz / 1000000));
        uint32_t start = millis(), frames = 0, worstUs = 0, phase = 0;
        while (millis() - start < 15000) {
            uint32_t t0 = micros();
            d.startWrite();
            for (int s = 0; s < H / STRIP_H; ++s) {
                uint16_t* b = buf[s & 1];
                // Moving diagonal stripes + 8px checker: easy to spot corruption.
                for (int y = 0; y < STRIP_H; ++y) {
                    int gy = s * STRIP_H + y;
                    for (int x = 0; x < W; ++x) {
                        bool stripe = ((x + gy + phase) >> 4) & 1;
                        bool check = ((x >> 3) ^ (gy >> 3)) & 1;
                        uint16_t c = stripe ? (check ? TFT_RED : TFT_PINK)
                                            : (check ? TFT_DARKGREEN : TFT_GREEN);
                        b[y * W + x] = __builtin_bswap16(c);   // panel byte order
                    }
                }
                // Label on top strip.
                d.waitDMA();
                d.pushImageDMA(0, s * STRIP_H, W, STRIP_H, b);
            }
            d.waitDMA();
            d.endWrite();
            d.setTextColor(TFT_WHITE, TFT_BLACK);
            d.setTextSize(2);
            d.setCursor(8, 8);
            uint32_t el = millis() - start + 1;
            d.printf(" %lu MHz  %4.1f fps ", (unsigned long)(hz / 1000000),
                     frames * 1000.0f / el);
            uint32_t dt = micros() - t0;
            if (dt > worstUs) worstUs = dt;
            ++frames;
            phase += 2;
        }
        float fps = frames * 1000.0f / 15000.0f;
        Serial.printf("SPI %lu MHz: %.1f fps, worst frame %.1f ms\n",
                      (unsigned long)(hz / 1000000), fps, worstUs / 1000.0f);
    }
    d.setSpiClock(CYD_TFT_SPI_HZ);
    heap_caps_free(buf[0]);
    heap_caps_free(buf[1]);
    Serial.println("\nSweep done. Note the highest clock with a clean image.");
}

}  // namespace

void runTestPattern(CydDisplay& d, const PanelDetectResult& det) {
    drawPattern(d, det);
    delay(10000);
    runSweep(d);
    drawPattern(d, det);
    d.setCursor(4, 204);
    d.setTextSize(1);
    d.print("Sweep finished - see serial console. Reset to repeat.");
}

}  // namespace hal

#endif  // CYD_TEST_PATTERN
