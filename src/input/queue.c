// queue.c - key event queue (circular buffer)
//
// The KeyEvents struct is from the course template (queue.h). This is a
// standard circular buffer: https://en.wikipedia.org/wiki/Circular_buffer
// The keypad timer interrupt pushes, the main loop pops. Only one side
// writes head and only one side writes tail, so no lock is needed.

#include "input/queue.h"

#define QUEUE_SIZE 32

KeyEvents kev = { .head = 0, .tail = 0 };

void key_push(uint16_t value) {
    uint16_t next = (kev.head + 1) % QUEUE_SIZE;
    if (next == kev.tail) {
        return;   // queue is full, drop this key
    }
    kev.q[kev.head] = value;
    kev.head = next;
}

bool key_try_pop(uint16_t *value) {
    if (kev.tail == kev.head) {
        return false;   // empty
    }
    *value = kev.q[kev.tail];
    kev.tail = (kev.tail + 1) % QUEUE_SIZE;
    return true;
}

uint16_t key_pop() {
    uint16_t value;
    // wait until something shows up
    while (!key_try_pop(&value)) {
        tight_loop_contents();
    }
    return value;
}
