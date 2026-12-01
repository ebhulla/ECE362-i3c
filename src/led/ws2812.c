// ws2812.c - drives the WS2812 LED strip with PIO
//
// put_pixel() and the GRB packing are from the pico-examples ws2812 example:
//   https://github.com/raspberrypi/pico-examples/tree/master/pio/ws2812
// The PIO program (ws2812.pio) is the one from that example / the course's
// WS2812 project: https://github.com/ece362-purdue/proton-labs/tree/main/project-ws2812
// WS2812B datasheet (GRB order, >50 us low to latch):
//   https://cdn-shop.adafruit.com/datasheets/WS2812B.pdf
//
// The whole strip shows one color. A repeating timer redraws it 50 times a
// second so the breathing stays smooth even when main is busy.

#include <math.h>
#include "led/ws2812.h"
#include "config.h"
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "ws2812.pio.h"

#define WS_BITRATE 800000   // 800 kHz, from the datasheet

#define PI 3.14159265f

static PIO  led_pio;
static uint led_sm;
static bool initialized = false;
static volatile led_mode_t current_mode = LED_MODE_OFF;
static repeating_timer_t frame_timer;

// same as put_pixel() in pico-examples: the PIO shifts out the top 24 bits,
// in G R B order
static void put_pixel(uint8_t r, uint8_t g, uint8_t b) {
    uint32_t grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;
    pio_sm_put_blocking(led_pio, led_sm, grb << 8);
}

// breathing brightness from 0 to 1.
// 0.5 - 0.5*cos(...) goes smoothly 0 -> 1 -> 0 once per period.
// squaring it makes it look more even, because our eyes see small
// LED brightness changes at the low end way more than at the high end
static float breath(uint32_t period_ms) {
    uint32_t now_ms = to_ms_since_boot(get_absolute_time());
    float phase = (float)(now_ms % period_ms) / (float)period_ms;   // 0 to 1
    float s = 0.5f - 0.5f * cosf(2.0f * PI * phase);
    return s * s;
}

// work out the color for the current mode and send it to every LED
static void draw_strip(void) {
    // full-scale color for each mode
    uint8_t r = 0, g = 0, b = 0;
    int period = 0;                     // 0 = solid, otherwise breathe
    int level = LED_MAX_BRIGHTNESS;

    if (current_mode == LED_MODE_NORMAL) {          // slow green
        g = 255;
        period = BREATH_NORMAL_MS;
    } else if (current_mode == LED_MODE_HIGH) {     // fast red
        r = 255;
        period = BREATH_ALERT_MS;
    } else if (current_mode == LED_MODE_LOW) {      // fast yellow
        r = 255;
        g = 140;
        period = BREATH_ALERT_MS;
    } else if (current_mode == LED_MODE_SETUP) {    // dim solid blue
        b = 255;
        level = LED_MAX_BRIGHTNESS / 3;
    } else if (current_mode == LED_MODE_ERROR) {    // solid purple
        r = 140;
        b = 255;
        level = LED_MAX_BRIGHTNESS / 2;
    }
    // LED_MODE_OFF leaves everything at 0

    if (period > 0) {
        level = LED_MIN_BRIGHTNESS + (int)((LED_MAX_BRIGHTNESS - LED_MIN_BRIGHTNESS) * breath(period));
    }

    // scale the color down to the brightness level
    uint8_t r_out = (r * level) / 255;
    uint8_t g_out = (g * level) / 255;
    uint8_t b_out = (b * level) / 255;

    for (int i = 0; i < LED_COUNT; i++) {
        put_pixel(r_out, g_out, b_out);
    }
    // the next frame is 20 ms away, way longer than the 50 us the strip
    // needs to latch, so we don't have to wait here
}

// timer callback, every LED_FRAME_MS
static bool frame_callback(repeating_timer_t *t) {
    draw_strip();
    return true;
}

bool ws2812_init(uint data_pin) {
    if (initialized) {
        return false;
    }
    uint offset;
    // grab any free PIO state machine and load the program into it
    bool ok = pio_claim_free_sm_and_add_program_for_gpio_range(&ws2812_program, &led_pio, &led_sm,
                                                               &offset, data_pin, 1, true);
    if (!ok) {
        return false;
    }
    ws2812_program_init(led_pio, led_sm, offset, data_pin, WS_BITRATE, false);
    initialized = true;

    add_repeating_timer_ms(-LED_FRAME_MS, frame_callback, NULL, &frame_timer);
    return true;
}

void ws2812_set_mode(led_mode_t mode) {
    current_mode = mode;
}
