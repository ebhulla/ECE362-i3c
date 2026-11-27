#ifndef PINS_H
#define PINS_H


// header pin numbers in ()
#define LCD_CS     17   // (3) SPI0 CSn (driven as plain GPIO)
#define LCD_SCK    18   // (7) SPI0 SCK
#define LCD_MOSI   19   // (6) SPI0 TX
#define LCD_RESET  20   // (4) RESET
#define LCD_DC     21   // (5) DC/RS
// If the screen stays white/blank after flashing, swap LCD_RESET and LCD_DC.

// aliases used by lcd.c
#define CS_NUM     LCD_CS
#define SCK_NUM    LCD_SCK
#define MOSI_NUM   LCD_MOSI
#define RESET_NUM  LCD_RESET
#define DC_NUM     LCD_DC


#define SHT40_SDA  32   // I2C0 SDA
#define SHT40_SCL  33   // I2C0 SCL


#define BH1750_SDA 14   // I2C1 SDA
#define BH1750_SCL 15   // I2C1 SCL


#define WS2812_PIN 29


#define KEYPAD_ROW_BASE 2   // GP2-GP5
#define KEYPAD_COL_BASE 6   // GP6-GP9

#endif