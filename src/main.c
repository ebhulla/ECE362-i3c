// main.c - ECE 362 final project: environment monitor
//
// Reads temperature + humidity (SHT40) and light (BH1750) once a second,
// compares them to ranges the user types in on the keypad, shows everything
// on the TFT, breathes the LED strip green / red / yellow, and logs to the SD card.
//
// Pico SDK reference (I2C, SPI, PIO, timers, GPIO):
//   https://www.raspberrypi.com/documentation/pico-sdk/
// RP2350 datasheet (pin functions):
//   https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf
// Course labs this builds on:
//   https://github.com/ece362-purdue/proton-labs
//
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pico/stdlib.h"

#include "pins.h"
#include "config.h"
#include "sensor_data.h"
#include "sensor/sht40.h"
#include "sensor/bh1750.h"
#include "display/ui.h"
#include "display/lcd.h"
#include "led/ws2812.h"
#include "input/keypad.h"
#include "storage/sd_logger.h"

// ---------------------------------------------------------------------------
// After reset: 6 setup screens -> Temp low, Temp high, RH low, RH high,
// Light low, Light high. Each one shows the suggested ideal range and the
// live reading.
//   setup:   0-9 digits, * = '.', C = backspace, # = accept
//            (# with nothing typed uses the value shown), A = skip setup
//   monitor: A = back to setup, B = flip readings / ranges page
// LEDs: slow green breath = all in range, fast red = something above,
//       fast yellow = something below, purple = sensor error, blue = setup
// ---------------------------------------------------------------------------

typedef enum { MODE_SETUP, MODE_MONITOR } app_mode_t;
typedef enum { PAGE_READINGS, PAGE_RANGES } page_t;

static settings_t settings;
static settings_t edit;                 // working copy while in setup
static readings_t readings;
static sensor_status_t status[CH_COUNT] = { SENSOR_IDLE, SENSOR_IDLE, SENSOR_IDLE };

static app_mode_t mode;
static page_t page;

static avg_t avg[CH_COUNT];             // last AVG_WINDOW readings per channel (monitor mode only)

// ---------------- setup state ----------------

#define SETUP_FIELDS (CH_COUNT * 2)     // low + high for each channel
#define INPUT_MAX    7

static int  field;                      // 0..5
static char input[INPUT_MAX + 1];
static int  input_len;

static inline channel_t field_ch(int f) { return (channel_t)(f / 2); }
static inline bool field_is_high(int f) { return (f % 2) == 1; }

// pointer to the number this setup screen is editing
static float *field_ptr(settings_t *s, int f) {
    range_t *r = &s->r[field_ch(f)];
    if (field_is_high(f)) {
        return &r->high;
    }
    return &r->low;
}

// returns NULL if ok, otherwise a message for the screen
static const char *validate(int f, float v) {
    static char msg[32];
    channel_t ch = field_ch(f);

    switch (ch) {
        case CH_TEMP:  if (v < -40.0f || v > 125.0f) return "range is -40 to 125"; break;
        case CH_RH:    if (v < 0.0f   || v > 100.0f) return "range is 0 to 100";   break;
        case CH_LIGHT: if (v < 0.0f   || v > 65535.0f) return "range is 0 to 65535"; break;
        default: break;
    }
    if (field_is_high(f) && v <= edit.r[ch].low) {
        snprintf(msg, sizeof msg, "must be above %.1f", edit.r[ch].low);
        return msg;
    }
    return NULL;
}

static void show_field(void) {
    input_len = 0;
    input[0] = '\0';
    channel_t ch = field_ch(field);
    float def = *field_ptr(&edit, field);
    // if the old high is now below the new low, suggest something sane
    if (field_is_high(field) && def <= edit.r[ch].low) {
        if (suggested_range[ch].high > edit.r[ch].low) {
            def = suggested_range[ch].high;
        } else {
            def = edit.r[ch].low + 1.0f;
        }
        *field_ptr(&edit, field) = def;
    }
    ui_draw_setup(field + 1, SETUP_FIELDS, ch, field_is_high(field), def);
    ui_setup_live(ch, readings.value[ch], readings.ok[ch]);
}

static void sd_show_status(void);
static void sd_flush(void);

static void enter_setup(void) {
    sd_flush();                         // make sure logged rows are on the card
    mode = MODE_SETUP;
    edit = settings;
    field = 0;
    for (int ch = 0; ch < CH_COUNT; ch++) status[ch] = SENSOR_IDLE;
    show_field();
}

static void enter_monitor(void) {
    mode = MODE_MONITOR;
    page = PAGE_READINGS;
    for (int ch = 0; ch < CH_COUNT; ch++) {
        status[ch] = SENSOR_NORMAL;
        avg_reset(&avg[ch]);            // averages start fresh after setup
    }
    ui_draw_monitor(&settings);
    sd_show_status();
}

static void setup_key(char k) {
    if (k >= '0' && k <= '9') {
        if (input_len < INPUT_MAX) {
            input[input_len++] = k;
            input[input_len] = '\0';
        }
    } else if (k == '*') {
        if (input_len < INPUT_MAX && strchr(input, '.') == NULL) {
            input[input_len++] = '.';
            input[input_len] = '\0';
        }
    } else if (k == 'C') {
        if (input_len > 0) input[--input_len] = '\0';
    } else if (k == '#') {
        float v;
        if (input_len > 0) {
            v = strtof(input, NULL);         // what they typed
        } else {
            v = *field_ptr(&edit, field);    // nothing typed = keep the value shown
        }
        const char *err = validate(field, v);
        if (err) {
            ui_setup_message(err, RED);
            input_len = 0;
            input[0] = '\0';
            ui_setup_input(input);
            return;
        }
        *field_ptr(&edit, field) = v;
        field++;
        if (field >= SETUP_FIELDS) {
            settings = edit;
            printf("ranges: T %.1f-%.1f  RH %.1f-%.1f  L %.0f-%.0f\n",
                   settings.r[0].low, settings.r[0].high,
                   settings.r[1].low, settings.r[1].high,
                   settings.r[2].low, settings.r[2].high);
            enter_monitor();
        } else {
            show_field();
        }
        return;
    } else if (k == 'A') {
        enter_monitor();                // skip, keep the old ranges
        return;
    } else {
        return;                         // B, D do nothing in setup
    }
    ui_setup_message(NULL, BLACK);
    ui_setup_input(input);
}

// ---------------- sensors ----------------

static bool bh1750_ready = false;

static void read_sensors(void) {
    float t, rh, lux;

    sht40_status_t s1 = sht40_read(&t, &rh);
    readings.ok[CH_TEMP] = readings.ok[CH_RH] = (s1 == SHT40_OK);
    if (s1 == SHT40_OK) {
        readings.value[CH_TEMP] = t;
        readings.value[CH_RH] = rh;
    } else {
        printf("sht40 error %d\n", s1);
    }

    if (!bh1750_ready) {
        bh1750_ready = (bh1750_init() == BH1750_OK);
    }
    bool light_ok = bh1750_ready && (bh1750_read(&lux) == BH1750_OK);
    readings.ok[CH_LIGHT] = light_ok;
    if (light_ok) {
        readings.value[CH_LIGHT] = lux;
    } else {
        printf("bh1750 error\n");
        bh1750_ready = false;
    }

    if (mode == MODE_MONITOR) {
        for (int ch = 0; ch < CH_COUNT; ch++) {
            status[ch] = evaluate_channel(ch, readings.value[ch], readings.ok[ch],
                                          &settings.r[ch], status[ch]);
            if (readings.ok[ch]) {
                avg_push(&avg[ch], readings.value[ch]);   // only good readings count
            }
        }
    }

    printf("T=%.2f C  RH=%.2f %%  L=%.0f lx  [%d %d %d]",
           readings.value[CH_TEMP], readings.value[CH_RH], readings.value[CH_LIGHT],
           status[CH_TEMP], status[CH_RH], status[CH_LIGHT]);
    if (mode == MODE_MONITOR) {
        printf("  avg%d: %.2f C %.2f %% %.0f lx", AVG_WINDOW,
               avg_value(&avg[CH_TEMP]), avg_value(&avg[CH_RH]), avg_value(&avg[CH_LIGHT]));
    }
    printf("\n");
}

static void monitor_key(char k) {
    if (k == 'A') {
        enter_setup();
    } else if (k == 'B') {
        if (page == PAGE_READINGS) {
            page = PAGE_RANGES;
            ui_draw_thresholds(&settings);
        } else {
            page = PAGE_READINGS;
            ui_draw_monitor(&settings);
            ui_update_monitor(&readings, status, avg);
            sd_show_status();
        }
    }
}

// ---------------- SD card logging ----------------

static bool sd_ok = false;
static absolute_time_t sd_retry_at;

static const char *status_str(sensor_status_t s) {
    switch (s) {
        case SENSOR_HIGH:  return "HIGH";
        case SENSOR_LOW:   return "LOW";
        case SENSOR_ERROR: return "ERR";
        default:           return "OK";
    }
}

static void sd_show_status(void) {
    if (mode != MODE_MONITOR || page != PAGE_READINGS) return;
    char line[40];
    if (sd_ok) {
        snprintf(line, sizeof line, "SD: logging DATA.CSV (%lu rows)",
                 (unsigned long)sd_logger_rows());
        ui_show_sd(line, GREEN);
    } else {
        ui_show_sd("SD: no card (retrying)", GRAY);
    }
}

static void sd_try_init(void) {
    sd_ok = sd_logger_init();
    sd_retry_at = make_timeout_time_ms(SD_RETRY_MS);
}

static void sd_fail(const char *what) {
    printf("sd: %s failed, will retry\n", what);
    sd_logger_close();
    sd_ok = false;
    sd_retry_at = make_timeout_time_ms(SD_RETRY_MS);
}

static void sd_flush(void) {
    if (sd_ok && !sd_logger_sync()) sd_fail("sync");
}

// one CSV row per sensor read while in monitor mode
static void sd_log_reading(void) {
    if (!sd_ok) {
        if (absolute_time_diff_us(get_absolute_time(), sd_retry_at) > 0) return;
        sd_try_init();
        if (!sd_ok) return;
    }
    sensor_log_record_t rec = {
        .timestamp_ms    = to_ms_since_boot(get_absolute_time()),
        .temp            = readings.value[CH_TEMP],
        .humidity        = readings.value[CH_RH],
        .light           = readings.value[CH_LIGHT],
        .avg_temp        = avg_value(&avg[CH_TEMP]),
        .avg_humidity    = avg_value(&avg[CH_RH]),
        .avg_light       = avg_value(&avg[CH_LIGHT]),
        .temp_status     = status_str(status[CH_TEMP]),
        .humidity_status = status_str(status[CH_RH]),
        .light_status    = status_str(status[CH_LIGHT]),
    };
    if (!sd_logger_log(&rec)) {
        sd_fail("write");
        return;
    }
    if (sd_logger_rows() % SD_SYNC_EVERY == 0) {
        sd_flush();
    }
}

// ---------------- LEDs ----------------

// whole strip shows the worst thing going on: above > below > error > ok
static led_mode_t pick_led_mode(void) {
    if (mode == MODE_SETUP) return LED_MODE_SETUP;
    bool hi = false, lo = false, err = false;
    for (int ch = 0; ch < CH_COUNT; ch++) {
        if (status[ch] == SENSOR_HIGH)  hi = true;
        if (status[ch] == SENSOR_LOW)   lo = true;
        if (status[ch] == SENSOR_ERROR) err = true;
    }
    if (hi)  return LED_MODE_HIGH;
    if (lo)  return LED_MODE_LOW;
    if (err) return LED_MODE_ERROR;
    return LED_MODE_NORMAL;
}

// ---------------- main ----------------

int main(void) {
    stdio_init_all();
    sleep_ms(1000);
    printf("environment monitor starting\n");


    ui_init();
    sht40_init();
    bh1750_ready = (bh1750_init() == BH1750_OK);
    if (!bh1750_ready) printf("bh1750 init failed (check wiring / address)\n");
    if (!ws2812_init(WS2812_PIN)) printf("ws2812 init failed (no free PIO SM?)\n");
    keypad_init();
    sd_try_init();                      // fine if there's no card, it retries later
    if (!sd_ok) printf("sd: no card at boot, will retry every %d s\n", SD_RETRY_MS / 1000);

    settings_load_defaults(&settings);
    read_sensors();                     // so the first setup screen has a "Now:" value
    enter_setup();

    absolute_time_t next_read = make_timeout_time_ms(SENSOR_PERIOD_MS);

    for (;;) {
        char k = keypad_get_press();
        if (k) {
            printf("key %c\n", k);
            if (mode == MODE_SETUP) setup_key(k);
            else                    monitor_key(k);
        }

        if (absolute_time_diff_us(get_absolute_time(), next_read) <= 0) {
            next_read = make_timeout_time_ms(SENSOR_PERIOD_MS);
            read_sensors();
            if (mode == MODE_SETUP) {
                channel_t ch = field_ch(field);
                ui_setup_live(ch, readings.value[ch], readings.ok[ch]);
            } else {
                sd_log_reading();
                if (page == PAGE_READINGS) {
                    ui_update_monitor(&readings, status, avg);
                    sd_show_status();
                }
            }
        }

        ws2812_set_mode(pick_led_mode());   // the LED timer does the actual drawing
        sleep_ms(5);
    }
}
