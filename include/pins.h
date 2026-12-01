// pins.h - every GPIO we use, in one place
//
// Pin functions (which GPIO can be SPI0 SCK, I2C1 SDA, etc.) are from the
// GPIO function table in the RP2350 datasheet:
//   https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf
// GP21 and GP26 are avoided because the Proton has pushbutton debounce
// caps on them (see the Proton TFT project page):
//   https://github.com/ece362-purdue/proton-labs/tree/main/project-lcd

#ifndef PINS_H
#define PINS_H

// ---------------- TFT display (MSP2202 / ILI9341), SPI0 ----------------
// display header pin numbers in ()
#define LCD_CS     17   // (3) CS   - SPI0 CSn pin (driven as plain GPIO)
#define LCD_SCK    18   // (7) SCK  - SPI0 SCK
#define LCD_MOSI   19   // (6) SDI  - SPI0 TX
#define LCD_RESET  20   // (4) nRESET
#define LCD_DC     16   // (5) DC   - NOT GP21: GP21/GP26 have the onboard button debounce caps

// aliases used by lcd.c
#define CS_NUM     LCD_CS
#define SCK_NUM    LCD_SCK
#define MOSI_NUM   LCD_MOSI
#define RESET_NUM  LCD_RESET
#define DC_NUM     LCD_DC

// ---------------- SD card (on the TFT board's right-hand header), SPI1 ----------------
// avoid GP26 (button debounce cap). MISO wants a 10k pull-up to 3.3V (official schematic);
// the internal pull-up is also turned on in sd_hw.c
#define SD_CS      25   // (1) SD_CS   - plain GPIO
#define SD_MOSI    31   // (2) SD_MOSI - SPI1 TX
#define SD_MISO    28   // (3) SD_MISO - SPI1 RX
#define SD_SCK     30   // (4) SD_CLK  - SPI1 SCK


#define SHT40_SDA  32   // I2C0 SDA
#define SHT40_SCL  33   // I2C0 SCL


#define BH1750_SDA 14   // I2C1 SDA
#define BH1750_SCL 15   // I2C1 SCL


#define WS2812_PIN 29


#define KEYPAD_ROW_BASE 2   // GP2-GP5
#define KEYPAD_COL_BASE 6   // GP6-GP9

#endif