// sensor_data.c - ranges, in/out of range checks, and the 5-reading average

#include "sensor_data.h"
#include "config.h"

const char *const channel_name[CH_COUNT] = { "Temp", "RH", "Light" };
const char *const channel_long[CH_COUNT] = { "Temperature", "Humidity", "Light" };
const char *const channel_unit[CH_COUNT] = { "C", "%", "lx" };

// suggested "ideal" ranges, shown on the setup screens (values are in config.h)
const range_t suggested_range[CH_COUNT] = {
    { SUGGEST_TEMP_LOW, SUGGEST_TEMP_HIGH },
    { SUGGEST_RH_LOW,   SUGGEST_RH_HIGH   },
    { SUGGEST_LUX_LOW,  SUGGEST_LUX_HIGH  },
};

static const float hysteresis[CH_COUNT] = { HYST_TEMP, HYST_RH, HYST_LUX };

void settings_load_defaults(settings_t *s) {
    for (int ch = 0; ch < CH_COUNT; ch++) {
        s->r[ch] = suggested_range[ch];
    }
}

sensor_status_t evaluate_channel(channel_t ch, float value, bool ok,
                                 const range_t *r, sensor_status_t prev) {
    if (!ok) {
        return SENSOR_ERROR;
    }

    float h = hysteresis[ch];

    // still out of range from last time?
    if (prev == SENSOR_HIGH && value > r->high - h) {
        return SENSOR_HIGH;
    }
    if (prev == SENSOR_LOW && value < r->low + h) {
        return SENSOR_LOW;
    }

    if (value > r->high) {
        return SENSOR_HIGH;
    }
    if (value < r->low) {
        return SENSOR_LOW;
    }
    return SENSOR_NORMAL;
}

// ---------------- average of the last AVG_WINDOW readings ----------------


void avg_reset(avg_t *a) {
    a->count = 0;
    a->next = 0;
}

void avg_push(avg_t *a, float value) {
    a->buf[a->next] = value;
    a->next++;
    if (a->next == AVG_WINDOW) {
        a->next = 0; // wrap around
    }
    if (a->count < AVG_WINDOW) {
        a->count++;
    }
}

float avg_value(const avg_t *a) {
    if (a->count == 0) {
        return 0.0f;
    }
    float sum = 0.0f;
    for (int i = 0; i < a->count; i++) {
        sum += a->buf[i];
    }
    return sum / a->count;
}
