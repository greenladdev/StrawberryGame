// Pin map for the AITRIP ESP32-2432S028R ("Cheap Yellow Display").
// Same on the single-USB (ILI9341) and USB-C + micro-USB "2USB" (ST7789) variants.
#pragma once

// ---- Display (HSPI) --------------------------------------------------------
#define CYD_TFT_SCLK      14
#define CYD_TFT_MOSI      13
#define CYD_TFT_MISO      12
#define CYD_TFT_CS        15
#define CYD_TFT_DC         2
#define CYD_TFT_RST       -1   // tied to EN
#define CYD_TFT_BL        21   // backlight, active high

// Display SPI write clock. Raised after hardware tuning (task 2.5).
#ifndef CYD_TFT_SPI_HZ
#define CYD_TFT_SPI_HZ    80000000   // tested clean on the ST7789 2USB board (task 2.5)
#endif
#define CYD_TFT_SPI_READ_HZ 10000000

// ---- Touch: XPT2046 on its own pins (driven as VSPI) ------------------------
#define CYD_TOUCH_SCLK    25
#define CYD_TOUCH_MOSI    32
#define CYD_TOUCH_MISO    39
#define CYD_TOUCH_CS      33
#define CYD_TOUCH_IRQ     36   // active low while touched
#define CYD_TOUCH_SPI_HZ  2500000

// ---- Audio: SC8002B amplifier on DAC2 ----------------------------------------
#define CYD_AUDIO_PIN     26

// ---- RGB LED (common anode -> active LOW) ------------------------------------
#define CYD_LED_R          4
#define CYD_LED_G         16
#define CYD_LED_B         17

// ---- Misc ------------------------------------------------------------------
#define CYD_BOOT_BUTTON    0   // active low; held at power-up => recalibrate touch
#define CYD_LDR           34   // light sensor (unused)
