#ifndef QUEUE_H
#define QUEUE_H

#include <stdbool.h>
#include <hardware/timer.h>
#include "pico/stdlib.h"

// Basic queue structure for tracking events
// Tracks 32 events, with each event being {pressed, key}
// bit 8 = 1 for pressed / 0 for released, bits 7:0 = ASCII of the key
typedef struct {
    uint16_t q[32];
    volatile uint16_t head;
    volatile uint16_t tail;
} KeyEvents;

// Global variable to hold key events
extern KeyEvents kev;

// Pop a key event, blocks until one is available
uint16_t key_pop();

// Non-blocking pop. returns false if the queue is empty
bool key_try_pop(uint16_t *value);

// Push a key event. Drops new keys if the queue is full
void key_push(uint16_t value);

#endif