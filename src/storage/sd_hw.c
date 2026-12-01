// sd_hw.c - SPI functions the course's diskio.c calls for the SD card
//
// Based on the ECE 362 SD card project:
//   https://github.com/ece362-purdue/proton-labs/tree/main/project-sdcard
// SD cards have to be started at 400 kHz or less in SPI mode, then you can speed up:
//   http://elm-chan.org/docs/mmc/mmc_e.html
// The SD card uses SPI1 because the TFT is on SPI0.

#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "pins.h"

#define SD_SPI        spi1
#define SD_BAUD_SLOW  (400 * 1000)          // for card init
#define SD_BAUD_FAST  (12 * 1000 * 1000)    // after init

static bool spi_ready = false;

void init_spi_sdcard(void) {
    if (spi_ready) {
        // already set up, just go back to slow speed for a re-init
        spi_set_baudrate(SD_SPI, SD_BAUD_SLOW);
        return;
    }

    gpio_init(SD_CS);
    gpio_set_dir(SD_CS, GPIO_OUT);
    gpio_put(SD_CS, 1);     // CS is active low, so start deselected

    spi_init(SD_SPI, SD_BAUD_SLOW);
    spi_set_format(SD_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);   // SPI mode 0

    gpio_set_function(SD_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(SD_MOSI, GPIO_FUNC_SPI);
    gpio_set_function(SD_MISO, GPIO_FUNC_SPI);
    gpio_pull_up(SD_MISO);  // MISO should idle high

    spi_ready = true;
}

void disable_sdcard(void) {
    gpio_put(SD_CS, 1);
    // send one extra byte so the card lets go of MISO (from elm-chan's SPI guide)
    uint8_t dummy = 0xff;
    spi_write_blocking(SD_SPI, &dummy, 1);
}

void enable_sdcard(void) {
    gpio_put(SD_CS, 0);
}

void sdcard_io_high_speed(void) {
    spi_set_baudrate(SD_SPI, SD_BAUD_FAST);
}

void init_sdcard_io(void) {
    init_spi_sdcard();
    disable_sdcard();
}
