#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "input/keypad.h"
#include "input/queue.h"
#include "pins.h"

// Same scheme as lab 3: drive one column high, read the four rows,
// move to the next column. index = col*4 + row
//   col 0 = GP6 (COL4: A B C D) ... col 3 = GP9 (COL1: * 7 4 1)
//   row bit 0 = GP2 (ROW4) ... row bit 3 = GP5 (ROW1)
static const char keymap[17] = "DCBA#9630852*741";

#define SCAN_PERIOD_MS 5      // each column gets 5 ms to settle, full scan = 20 ms
#define ROW_MASK  (0xFu << KEYPAD_ROW_BASE)
#define COL_MASK  (0xFu << KEYPAD_COL_BASE)

static volatile bool state[16];
static int col = 0;
static repeating_timer_t scan_timer;

static inline uint32_t read_rows(void) {
    return (gpio_get_all() >> KEYPAD_ROW_BASE) & 0xF;
}

static inline void drive_column(int c) {
    gpio_put_masked(COL_MASK, 1u << (KEYPAD_COL_BASE + c));
}

// runs every SCAN_PERIOD_MS in IRQ context.
// the column was driven at the end of the last call, so it's had time to settle
static bool scan_cb(repeating_timer_t *t) {
    (void)t;
    uint32_t rows = read_rows();

    for (int r = 0; r < 4; r++) {
        int idx = col * 4 + r;
        bool down = (rows >> r) & 1;
        if (down && !state[idx]) {
            state[idx] = true;
            key_push((1u << 8) | (uint8_t)keymap[idx]);
        } else if (!down && state[idx]) {
            state[idx] = false;
            key_push((uint8_t)keymap[idx]);
        }
    }

    col = (col + 1) & 3;
    drive_column(col);
    return true;   // keep repeating
}

void keypad_init(void) {
    gpio_init_mask(ROW_MASK | COL_MASK);
    gpio_set_dir_out_masked(COL_MASK);
    gpio_set_dir_in_masked(ROW_MASK);
    for (int r = 0; r < 4; r++) {
        gpio_pull_down(KEYPAD_ROW_BASE + r);   // rows idle low, go high when pressed
    }
    col = 0;
    drive_column(col);

    // negative period = call every N ms from the start of the last call
    add_repeating_timer_ms(-SCAN_PERIOD_MS, scan_cb, NULL, &scan_timer);
}

char keypad_get_press(void) {
    uint16_t ev;
    while (key_try_pop(&ev)) {
        if (ev & (1u << 8)) {
            return (char)(ev & 0xFF);
        }
    }
    return 0;
}