#ifndef KEYPAD_H
#define KEYPAD_H

#include <stdbool.h>

// sets up GP2-GP9 and starts a repeating timer that scans the keypad.
// key press/release events go into the kev queue (see queue.h)
void keypad_init(void);

// grabs the next *press* from the queue (releases are skipped).
// returns 0 if nothing was pressed.
char keypad_get_press(void);

#endif