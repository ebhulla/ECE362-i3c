// keypad.c - scans the 4x4 keypad
//
// Same idea as ECE 362 lab 3 (timers): drive one column high at a time,
// read the 4 rows, and the keymap string turns (column, row) into a key.
//   https://github.com/ece362-purdue/proton-labs/tree/main/lab3-timers
// The repeating timer comes from the pico-examples hello_timer example:
//   https://github.com/raspberrypi/pico-examples/blob/master/timer/hello_timer/hello_timer.c

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "input/keypad.h"
#include "input/queue.h"
#include "pins.h"

// index = col*4 + row, same keymap as lab 3
//   col 0 = GP6 (A B C D column) ... col 3 = GP9 (1 4 7 * column)
//   row 0 = GP2 (bottom row)     ... row 3 = GP5 (top row)
static const char keymap[17] = "DCBA#9630852*741";

#define SCAN_PERIOD_MS 5      // each column gets 5 ms, whole keypad every 20 ms

static volatile bool pressed[16];   // is each key down right now?
static int current_col = 0;
static repeating_timer_t scan_timer;

// turn on just one column (the others go low)
static void drive_column(int col) {
    for (int c = 0; c < 4; c++) {
        if (c == col) {
            gpio_put(KEYPAD_COL_BASE + c, 1);
        } else {
            gpio_put(KEYPAD_COL_BASE + c, 0);
        }
    }
}

// runs every 5 ms from the timer interrupt.
// the column was turned on at the end of the last call, so it has had
// 5 ms to settle before we read the rows (this also debounces the keys)
static bool scan_keypad(repeating_timer_t *t) {
    for (int row = 0; row < 4; row++) {
        int index = current_col * 4 + row;
        bool down = gpio_get(KEYPAD_ROW_BASE + row);

        if (down && !pressed[index]) {
            // just got pressed: bit 8 = 1 means "press"
            pressed[index] = true;
            key_push((1 << 8) | keymap[index]);
        } else if (!down && pressed[index]) {
            // just got released
            pressed[index] = false;
            key_push(keymap[index]);
        }
    }

    // move on to the next column (0,1,2,3,0,1,...)
    current_col++;
    if (current_col == 4) {
        current_col = 0;
    }
    drive_column(current_col);

    return true;   // keep the timer going
}

void keypad_init(void) {
    // columns are outputs
    for (int c = 0; c < 4; c++) {
        gpio_init(KEYPAD_COL_BASE + c);
        gpio_set_dir(KEYPAD_COL_BASE + c, GPIO_OUT);
    }
    // rows are inputs, pulled down so they read 0 unless a key connects them to a column
    for (int r = 0; r < 4; r++) {
        gpio_init(KEYPAD_ROW_BASE + r);
        gpio_set_dir(KEYPAD_ROW_BASE + r, GPIO_IN);
        gpio_pull_down(KEYPAD_ROW_BASE + r);
    }

    current_col = 0;
    drive_column(current_col);

    // negative time = run every 5 ms measured from the start of the last run
    add_repeating_timer_ms(-SCAN_PERIOD_MS, scan_keypad, NULL, &scan_timer);
}

char keypad_get_press(void) {
    uint16_t event;
    // skip over release events, we only care about presses
    while (key_try_pop(&event)) {
        if (event & (1 << 8)) {
            return (char)(event & 0xFF);
        }
    }
    return 0;   // nothing pressed
}
