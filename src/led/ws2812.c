#include <math.h>
#include "led/ws2812.h"
#include "config.h"
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/pio.h"
#include "ws2812.pio.h"

#define WS_BITRATE 800000

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct {
    uint8_t r, g, b;   // color at full scale, gets scaled by brightness
} rgb_t;

static const rgb_t C_GREEN  = {   0, 255,   0 };
static const rgb_t C_RED    = { 255,   0,   0 };
static const rgb_t C_YELLOW = { 255, 140,   0 };
static const rgb_t C_BLUE   = {   0,   0, 255 };
static const rgb_t C_PURPLE = { 140,   0, 255 };
static const rgb_t C_OFF    = {   0,   0,   0 };

static PIO  led_pio;
static uint led_sm;
static bool initialized = false;
static volatile led_mode_t cur_mode = LED_MODE_OFF;
static repeating_timer_t frame_timer;

// WS2812 wants GRB, MSB first. PIO shifts out the top 24 bits of the word
static inline void put_pixel(uint8_t r, uint8_t g, uint8_t b) {
    uint32_t grb = ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;
    pio_sm_put_blocking(led_pio, led_sm, grb << 8u);
}

// 0..1 breathing curve. cosine for a smooth in/out, squared so it
// looks even to the eye (LEDs look brighter than they are at low levels)
static float breath(uint32_t period_ms) {
    uint32_t ms = (uint32_t)(time_us_64() / 1000) % period_ms;
    float s = 0.5f - 0.5f * cosf(2.0f * (float)M_PI * (float)ms / (float)period_ms);
    return s * s;
}

static void render_frame(void) {
    rgb_t    color;
    uint32_t period = 0;     // 0 = solid, no breathing
    uint8_t  level  = LED_MAX_BRIGHTNESS;

    switch (cur_mode) {
        case LED_MODE_NORMAL: color = C_GREEN;  period = BREATH_NORMAL_MS; break;
        case LED_MODE_HIGH:   color = C_RED;    period = BREATH_ALERT_MS;  break;
        case LED_MODE_LOW:    color = C_YELLOW; period = BREATH_ALERT_MS;  break;
        case LED_MODE_SETUP:  color = C_BLUE;   level = LED_MAX_BRIGHTNESS / 3; break;
        case LED_MODE_ERROR:  color = C_PURPLE; level = LED_MAX_BRIGHTNESS / 2; break;
        default:              color = C_OFF;    break;
    }

    if (period) {
        level = LED_MIN_BRIGHTNESS +
                (uint8_t)((LED_MAX_BRIGHTNESS - LED_MIN_BRIGHTNESS) * breath(period));
    }

    uint8_t r = (uint8_t)((color.r * level) / 255);
    uint8_t g = (uint8_t)((color.g * level) / 255);
    uint8_t b = (uint8_t)((color.b * level) / 255);

    for (int i = 0; i < LED_COUNT; i++) {
        put_pixel(r, g, b);
    }
    // the gap until the next frame (20 ms) is way longer than the 50 us latch
}

// runs every LED_FRAME_MS in timer IRQ context
static bool frame_cb(repeating_timer_t *t) {
    (void)t;
    render_frame();
    return true;
}

bool ws2812_init(uint data_pin) {
    if (initialized) {
        return false;
    }
    uint offset;
    if (!pio_claim_free_sm_and_add_program_for_gpio_range(&ws2812_program, &led_pio, &led_sm,
                                                          &offset, data_pin, 1, true)) {
        return false;
    }
    ws2812_program_init(led_pio, led_sm, offset, data_pin, WS_BITRATE, false);
    initialized = true;

    add_repeating_timer_ms(-LED_FRAME_MS, frame_cb, NULL, &frame_timer);
    return true;
}

void ws2812_set_mode(led_mode_t mode) {
    cur_mode = mode;
}
