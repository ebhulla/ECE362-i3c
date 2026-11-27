#include "input/queue.h"

#define QSIZE (sizeof(kev.q) / sizeof(kev.q[0]))

KeyEvents kev = { .head = 0, .tail = 0 };

// one producer (keypad timer IRQ) and one consumer (main loop),
// so head/tail don't need a lock

void key_push(uint16_t value) {
    uint16_t next = (kev.head + 1) % QSIZE;
    if (next == kev.tail) {
        return;               // full, drop it
    }
    kev.q[kev.head] = value;
    kev.head = next;
}

bool key_try_pop(uint16_t *value) {
    if (kev.tail == kev.head) {
        return false;
    }
    *value = kev.q[kev.tail];
    kev.tail = (kev.tail + 1) % QSIZE;
    return true;
}

uint16_t key_pop() {
    uint16_t v;
    while (!key_try_pop(&v)) {
        tight_loop_contents();
    }
    return v;
}