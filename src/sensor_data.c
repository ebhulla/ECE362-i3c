#include "sensor_data.h"
#include "config.h"

const char *const channel_name[CH_COUNT] = { "Temp", "RH", "Light" };
const char *const channel_long[CH_COUNT] = { "Temperature", "Humidity", "Light" };
const char *const channel_unit[CH_COUNT] = { "C", "%", "lx" };

const range_t suggested_range[CH_COUNT] = {
    { SUGGEST_TEMP_LOW, SUGGEST_TEMP_HIGH },
    { SUGGEST_RH_LOW,   SUGGEST_RH_HIGH   },
    { SUGGEST_LUX_LOW,  SUGGEST_LUX_HIGH  },
};

static const float hyst[CH_COUNT] = { HYST_TEMP, HYST_RH, HYST_LUX };

void settings_load_defaults(settings_t *s) {
    for (int ch = 0; ch < CH_COUNT; ch++) {
        s->r[ch] = suggested_range[ch];
    }
}

sensor_status_t evaluate_channel(channel_t ch, float v, bool ok,
                                 const range_t *r, sensor_status_t prev) {
    if (!ok) {
        return SENSOR_ERROR;
    }

    float h = hyst[ch];

    // already out of range? stay that way until we're clearly back inside
    if (prev == SENSOR_HIGH && v > r->high - h) return SENSOR_HIGH;
    if (prev == SENSOR_LOW  && v < r->low  + h) return SENSOR_LOW;

    if (v > r->high) return SENSOR_HIGH;
    if (v < r->low)  return SENSOR_LOW;
    return SENSOR_NORMAL;
}
