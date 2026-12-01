#ifndef SENSOR_DATA_H
#define SENSOR_DATA_H

#include <stdbool.h>
#include "config.h"

typedef enum {
    SENSOR_NORMAL,   // inside [low, high]
    SENSOR_HIGH,     // above high
    SENSOR_LOW,      // below low
    SENSOR_ERROR,    // sensor didn't answer
    SENSOR_IDLE      // not being checked (setup mode)
} sensor_status_t;

typedef enum { CH_TEMP = 0, CH_RH, CH_LIGHT, CH_COUNT } channel_t;

// user's acceptable range for one channel
typedef struct {
    float low;
    float high;
} range_t;

typedef struct {
    range_t r[CH_COUNT];
} settings_t;

// latest readings
typedef struct {
    float value[CH_COUNT];   // temp C, RH %, lux
    bool  ok[CH_COUNT];      // false if that sensor failed this round
} readings_t;

// rolling average of the last AVG_WINDOW good readings for one channel
typedef struct {
    float buf[AVG_WINDOW];
    int   count;     // how many slots are filled (0..AVG_WINDOW)
    int   next;      // where the next reading goes
} avg_t;

void  avg_reset(avg_t *a);
void  avg_push(avg_t *a, float v);
float avg_value(const avg_t *a);   // 0 if empty

void settings_load_defaults(settings_t *s);

// compares a reading to its range. prev = last status (for hysteresis)
sensor_status_t evaluate_channel(channel_t ch, float value, bool ok,
                                 const range_t *r, sensor_status_t prev);

extern const char *const channel_name[CH_COUNT];   // short: "Temp"
extern const char *const channel_long[CH_COUNT];   // long:  "Temperature"
extern const char *const channel_unit[CH_COUNT];
extern const range_t suggested_range[CH_COUNT];

#endif
