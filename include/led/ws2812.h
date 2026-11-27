#ifndef WS2812_H
#define WS2812_H

#include <stdbool.h>
#include "hardware/pio.h"

// what the whole strip is showing
typedef enum {
    LED_MODE_OFF,
    LED_MODE_SETUP,    // solid dim blue
    LED_MODE_NORMAL,   // slow green breathing   (everything in range)
    LED_MODE_HIGH,     // fast red breathing     (something above range)
    LED_MODE_LOW,      // fast yellow breathing  (something below range)
    LED_MODE_ERROR     // solid purple           (a sensor isn't answering)
} led_mode_t;

// grabs a free PIO state machine and starts a 50 fps timer that
// redraws the strip, so breathing stays smooth even while main is busy
bool ws2812_init(uint data_pin);

void ws2812_set_mode(led_mode_t mode);

#endif
