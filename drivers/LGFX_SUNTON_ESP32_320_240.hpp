#pragma once

/*
LovyanGFX configuration:
  Display: ILI9341, SPI2 host: SPI2_HOST
  cfg.freq_write: max 40 MHz
  Touch: XPT2046, SPI3 host: VSPI_HOST
  Touch: cfg.pin_int = 36. If touch does not work, set it to -1.
*/

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

#define OFFSET_ROTATION 0

class Sunton_ESP32_320_240 : public lgfx::LGFX_Device {
  lgfx::Panel_ILI9341 _panel_instance;
  lgfx::Bus_SPI       _bus_instance;
  lgfx::Light_PWM     _light_instance;
  lgfx::Touch_XPT2046 _touch_instance;

public:
  Sunton_ESP32_320_240(void) {
    {
      auto cfg = _bus_instance.config();  // Get the bus config struct.
                                          // SPI bus settings
      cfg.spi_host   = HSPI_HOST;         // SPI2_HOST; Select the SPI host (VSPI_HOST or HSPI_HOST)
      cfg.spi_mode   = 0;                 // SPI mode (0 to 3)
      cfg.freq_write = 40000000;          // SPI clock for writes (max 80 MHz, rounded to an integer divisor of 80 MHz)
      cfg.freq_read  = 16000000;          // SPI clock for reads
      cfg.spi_3wire  = false;             // true if reads go through the MOSI pin
      cfg.use_lock   = true;              // true to use transaction locking
      cfg.dma_channel = 1;                // DMA channel (1 or 2; 0 = no DMA)
      cfg.pin_sclk   = 14;                // SCLK pin number (SCK)
      cfg.pin_mosi   = 13;                // MOSI pin number (SDI)
      cfg.pin_miso   = 12;                // MISO pin number (-1 = disable) (SDO)
      cfg.pin_dc     =  2;                // D/C pin number (-1 = disable) (RS)
      // If the SPI bus is shared with an SD card, always set MISO; do not leave it out.
      _bus_instance.config(cfg);          // Apply the settings to the bus.
      _panel_instance.setBus(&_bus_instance); // Attach the bus to the panel.
    }
    {
      auto cfg = _panel_instance.config();  // Get the panel config struct.
      cfg.pin_cs          =    15;  // CS pin number (-1 = disable)
      cfg.pin_rst         =    -1;  // RST pin number (-1 = disable)
      cfg.pin_busy        =    -1;  // BUSY pin number (-1 = disable)
      cfg.memory_width    =   240;  // Maximum width supported by the driver IC
      cfg.memory_height   =   320;  // Maximum height supported by the driver IC
      cfg.panel_width     =   240;  // Actual displayable width
      cfg.panel_height    =   320;  // Actual displayable height
      cfg.offset_x        =     0;  // Panel X offset
      cfg.offset_y        =     0;  // Panel Y offset
      cfg.offset_rotation =     0;  // Rotation offset, 0 to 7 (4 to 7 flip the image upside down)
      cfg.dummy_read_pixel =    8;  // Dummy read bits before reading pixel data
      cfg.dummy_read_bits =     1;  // Dummy read bits before reading data outside the pixels
      cfg.readable        =  true;  // true if the panel data can be read
      cfg.invert          = false;  // true if the panel's light and dark are inverted
      cfg.rgb_order       =  true;  // true if red and blue are swapped on the panel (ok)
      cfg.dlen_16bit      = false;  // true for panels that send data in 16-bit units
      cfg.bus_shared      = false;  // true if the bus is shared with the SD card
      _panel_instance.config(cfg);
    }
    {
      auto cfg = _light_instance.config();  // Get the backlight config struct.
      cfg.pin_bl = 21;                      // Backlight pin number (BL)
      cfg.invert = false;                   // true to invert backlight brightness
      cfg.freq   = 44100;                   // Backlight PWM frequency
      cfg.pwm_channel = 7;                  // PWM channel number to use
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);  // Attach the backlight to the panel.
    }
    {
      auto cfg = _touch_instance.config();
      cfg.x_min      = 300;    // Minimum raw X value from the touchscreen
      cfg.x_max      = 3900;   // Maximum raw X value from the touchscreen
      cfg.y_min      = 200;    // Minimum raw Y value from the touchscreen
      cfg.y_max      = 3700;   // Maximum raw Y value from the touchscreen
      cfg.pin_int    = -1;     // INT pin number (IRQ 36)
      cfg.bus_shared = false;  // true if the bus is shared with the display
      cfg.offset_rotation = 2; // Adjust if touch and display orientation don't match, 0 to 7
      // SPI connection
      cfg.spi_host = VSPI_HOST;  // Select the SPI host (HSPI_HOST or VSPI_HOST)
      cfg.freq = 1000000;        // SPI clock
      cfg.pin_sclk = 25;         // SCLK pin number (TP CLK)
      cfg.pin_mosi = 32;         // MOSI pin number (TP DIN)
      cfg.pin_miso = 39;         // MISO pin number (TP DOUT)
      cfg.pin_cs   = 33;         // CS pin number (TP CS)
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);  // Attach the touchscreen to the panel.
    }
    setPanel(&_panel_instance);
  }
};
