// bh1750.c - BH1750 ambient light sensor over I2C
//
// Commands and the lux = raw / 1.2 formula are from the ROHM BH1750FVI datasheet
// (datasheet link on this page):
//   https://www.digikey.com/en/products/detail/rohm-semiconductor/BH1750FVI-TR/2041441
// I2C setup follows the pico-examples I2C examples:
//   https://github.com/raspberrypi/pico-examples/tree/master/i2c

#include "pico/stdlib.h"
#include "sensor/bh1750.h"
#include "pins.h"

#define BH1750_I2C   i2c1
#define BH1750_ADDR  0x23            // ADDR pin to GND. it's 0x5C if ADDR is tied high
#define BH1750_BAUD  (100 * 1000)    // 100 kHz

// opcodes (datasheet "Instruction Set Architecture" table)
#define BH1750_POWER_ON    0x01
#define BH1750_RESET       0x07
#define BH1750_CONT_H_RES  0x10      // continuous, 1 lx resolution, ~120 ms per reading

#define BH1750_TIMEOUT_US  10000     // give up after 10 ms so a missing sensor can't hang us

static bh1750_status_t send_cmd(uint8_t cmd) {
    int n = i2c_write_timeout_us(BH1750_I2C, BH1750_ADDR, &cmd, 1, false, BH1750_TIMEOUT_US);
    if (n == 1) {
        return BH1750_OK;
    }
    return BH1750_ERR_NO_ACK;
}

bh1750_status_t bh1750_init(void) {
    i2c_init(BH1750_I2C, BH1750_BAUD);
    gpio_set_function(BH1750_SDA, GPIO_FUNC_I2C);
    gpio_set_function(BH1750_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(BH1750_SDA);
    gpio_pull_up(BH1750_SCL);

    bh1750_status_t st = send_cmd(BH1750_POWER_ON);
    if (st != BH1750_OK) {
        return st;
    }
    send_cmd(BH1750_RESET);               // clears the old reading
    st = send_cmd(BH1750_CONT_H_RES);
    sleep_ms(180);                        // datasheet: first H-res reading takes up to 180 ms
    return st;
}

bh1750_status_t bh1750_read(float *lux) {
    uint8_t buf[2];
    int n = i2c_read_timeout_us(BH1750_I2C, BH1750_ADDR, buf, 2, false, BH1750_TIMEOUT_US);
    if (n != 2) {
        return BH1750_ERR_READ;
    }
    uint16_t raw = (buf[0] << 8) | buf[1];   // high byte first
    *lux = raw / 1.2f;                       // datasheet formula
    return BH1750_OK;
}
