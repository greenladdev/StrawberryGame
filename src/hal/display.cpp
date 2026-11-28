#include "display.h"
#include "board_pins.h"

namespace hal {

bool CydDisplay::begin(PanelType type) {
    _type = type;

    {   // SPI bus (HSPI, DMA)
        auto cfg = _bus.config();
        cfg.spi_host = HSPI_HOST;
        cfg.spi_mode = 0;
        cfg.freq_write = CYD_TFT_SPI_HZ;
        cfg.freq_read = CYD_TFT_SPI_READ_HZ;
        cfg.spi_3wire = false;
        cfg.use_lock = true;
        cfg.dma_channel = SPI_DMA_CH_AUTO;
        cfg.pin_sclk = CYD_TFT_SCLK;
        cfg.pin_mosi = CYD_TFT_MOSI;
        cfg.pin_miso = CYD_TFT_MISO;
        cfg.pin_dc = CYD_TFT_DC;
        _bus.config(cfg);
    }

    lgfx::Panel_Device* panel =
        (type == PanelType::ILI9341) ? static_cast<lgfx::Panel_Device*>(&_ili9341)
                                     : static_cast<lgfx::Panel_Device*>(&_st7789);
    panel->setBus(&_bus);
    {
        auto cfg = panel->config();
        cfg.pin_cs = CYD_TFT_CS;
        cfg.pin_rst = CYD_TFT_RST;
        cfg.pin_busy = -1;
        cfg.memory_width = 240;
        cfg.memory_height = 320;
        cfg.panel_width = 240;
        cfg.panel_height = 320;
        cfg.offset_x = 0;
        cfg.offset_y = 0;
        cfg.offset_rotation = 0;
        cfg.readable = true;
        cfg.bus_shared = false;   // touch has its own pins
        if (type == PanelType::ILI9341) {
            cfg.invert = CYD_ILI9341_INVERT;
            cfg.rgb_order = CYD_ILI9341_BGR;
        } else {
            cfg.invert = CYD_ST7789_INVERT;
            cfg.rgb_order = CYD_ST7789_BGR;
        }
        panel->config(cfg);
    }

    {   // backlight
        auto cfg = _light.config();
        cfg.pin_bl = CYD_TFT_BL;
        cfg.invert = false;
        cfg.freq = 12000;
        cfg.pwm_channel = 7;
        _light.config(cfg);
        panel->setLight(&_light);
    }

    setPanel(panel);
    if (!init()) return false;
    setRotation(CYD_ROTATION);
    setBrightness(255);
    return true;
}

}  // namespace hal
