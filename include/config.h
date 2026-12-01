#ifndef CONFIG_H
#define CONFIG_H

// ---------------- suggested ideal ranges ----------------
// shown on the setup screens, and used as the value if the user
// just presses # without typing anything
#define SUGGEST_TEMP_LOW     18.0f   // C
#define SUGGEST_TEMP_HIGH    27.0f
#define SUGGEST_RH_LOW       40.0f   // %RH
#define SUGGEST_RH_HIGH      60.0f
#define SUGGEST_LUX_LOW     200.0f   // lux
#define SUGGEST_LUX_HIGH   2000.0f

// hysteresis: once a reading leaves the range it has to come back
// this far inside before it counts as normal again (stops flicker at the edge)
#define HYST_TEMP             0.3f
#define HYST_RH               1.0f
#define HYST_LUX             10.0f

#define SENSOR_PERIOD_MS   1000      // how often the sensors get read
#define AVG_WINDOW            5      // monitor page shows the average of the last N readings

// ---------------- SD card logging ----------------
#define SD_SYNC_EVERY         5      // flush DATA.CSV to the card every N rows (~5 s)
#define SD_RETRY_MS       15000      // if the card is missing / fails, try again this often

// ---------------- LED strip ----------------
#define LED_COUNT            30      // number of LEDs on your strip (all of them breathe)
#define LED_MAX_BRIGHTNESS   60      // 0-255, top of the breath. keep it low for USB power
#define LED_MIN_BRIGHTNESS    3      // bottom of the breath
#define BREATH_NORMAL_MS   4000      // in range: slow green breath (one full cycle)
#define BREATH_ALERT_MS     900      // above / below range: fast red / yellow breath
#define LED_FRAME_MS         20      // 50 fps refresh

#endif
