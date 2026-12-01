// ui.c - all the TFT screens: setup, monitor (readings + averages), ranges
//
// Drawing uses the course's LCD driver (lcd.c), from the Proton TFT project:
//   https://github.com/ece362-purdue/proton-labs/tree/main/project-lcd
// which is adapted from the lcdwiki examples for our display (MSP2202, ILI9341):
//   https://www.lcdwiki.com/2.2inch_SPI_Module_ILI9341_SKU:MSP2202

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "display/ui.h"
#include "display/lcd.h"

// screen is 240 x 320 portrait. size 16 font = 8 px wide -> 30 chars per row
#define SCR_W        240

#define ROW_TITLE    10
#define ROW_CH0      44
#define CH_SPACING   50       // per channel: value (16pt), average (12pt), range (12pt)
#define ROW_SD       280
#define ROW_BANNER   196
#define BANNER_H     76
#define ROW_HINT     300

#define DARKGREEN    0x03E0

static const char *const ch_label[CH_COUNT] = { "Temp: ", "RH:   ", "Light:" };

static sensor_status_t last_banner[CH_COUNT];
static bool banner_valid = false;

// ---------------- helpers ----------------

// value as text, no padding. temp/RH get 1 decimal, light is whole lux
static void fmtv(char *buf, size_t n, channel_t ch, float v) {
    if (ch == CH_LIGHT) snprintf(buf, n, "%.0f", v);
    else                snprintf(buf, n, "%.1f", v);
}

static void draw_title(const char *t) {
    LCD_DrawString(10, ROW_TITLE, CYAN, BLACK, t, 16, 0);
    LCD_DrawLine(0, ROW_TITLE + 22, SCR_W - 1, ROW_TITLE + 22, GRAY);
}

static void draw_hint(const char *h) {
    LCD_DrawFillRectangle(0, ROW_HINT, SCR_W - 1, ROW_HINT + 14, BLACK);
    LCD_DrawString(4, ROW_HINT, GRAY, BLACK, h, 12, 0);
}

static uint16_t status_color(sensor_status_t s) {
    switch (s) {
        case SENSOR_HIGH:  return RED;
        case SENSOR_LOW:   return YELLOW;
        case SENSOR_ERROR: return MAGENTA;
        default:           return GREEN;
    }
}

static const char *status_text(sensor_status_t s) {
    switch (s) {
        case SENSOR_HIGH:  return "HIGH";
        case SENSOR_LOW:   return "LOW";
        case SENSOR_ERROR: return "ERR";
        default:           return "OK";
    }
}

// ---------------- init ----------------

void ui_init(void) {
    init_spi_lcd();
    LCD_Setup();
    LCD_Clear(BLACK);
    draw_title("Environment Monitor");
    LCD_DrawString(10, 60, WHITE, BLACK, "starting up...", 16, 0);
}

// ---------------- monitor page ----------------

void ui_draw_monitor(const settings_t *s) {
    char line[40], lo[12], hi[12];
    LCD_Clear(BLACK);
    draw_title("Environment Monitor");

    for (int ch = 0; ch < CH_COUNT; ch++) {
        int y = ROW_CH0 + ch * CH_SPACING;
        LCD_DrawString(10, y, WHITE, BLACK, ch_label[ch], 16, 0);
        fmtv(lo, sizeof lo, ch, s->r[ch].low);
        fmtv(hi, sizeof hi, ch, s->r[ch].high);
        snprintf(line, sizeof line, "range %s - %s %s", lo, hi, channel_unit[ch]);
        LCD_DrawString(18, y + 34, GRAY, BLACK, line, 12, 0);
        LCD_DrawString(18, y + 20, CYAN, BLACK, "avg of last 5: --", 12, 0);
    }

    banner_valid = false;
    draw_hint("A: setup    B: ranges");
}

void ui_update_monitor(const readings_t *r, const sensor_status_t st[CH_COUNT],
                       const avg_t avg[CH_COUNT]) {
    char line[40], v[12];

    // readings, padded so old digits get overwritten
    for (int ch = 0; ch < CH_COUNT; ch++) {
        int y = ROW_CH0 + ch * CH_SPACING;
        if (r->ok[ch]) {
            fmtv(v, sizeof v, ch, r->value[ch]);
            snprintf(line, sizeof line, "%7s %-2s  %-4s", v, channel_unit[ch], status_text(st[ch]));
        } else {
            snprintf(line, sizeof line, "%7s %-2s  %-4s", "---", "", "ERR");
        }
        LCD_DrawString(58, y, status_color(st[ch]), BLACK, line, 16, 0);

        // average of the last AVG_WINDOW readings, with how many it has so far
        if (avg[ch].count > 0) {
            fmtv(v, sizeof v, ch, avg_value(&avg[ch]));
            snprintf(line, sizeof line, "avg of last %d: %s %s (%d/%d)      ",
                     AVG_WINDOW, v, channel_unit[ch], avg[ch].count, AVG_WINDOW);
        } else {
            snprintf(line, sizeof line, "avg of last %d: --              ", AVG_WINDOW);
        }
        LCD_DrawString(18, y + 20, CYAN, BLACK, line, 12, 0);
    }

    // banner only redraws when a status changes (no flicker)
    bool changed = !banner_valid;
    for (int ch = 0; ch < CH_COUNT; ch++) {
        if (st[ch] != last_banner[ch]) changed = true;
    }
    if (!changed) return;
    memcpy(last_banner, st, sizeof last_banner);
    banner_valid = true;

    // same priority as the LED strip: above > below > error > ok
    bool any_hi = false, any_lo = false, any_err = false;
    for (int ch = 0; ch < CH_COUNT; ch++) {
        if (st[ch] == SENSOR_HIGH)  any_hi = true;
        if (st[ch] == SENSOR_LOW)   any_lo = true;
        if (st[ch] == SENSOR_ERROR) any_err = true;
    }
    uint16_t bg = DARKGREEN;
    if (any_hi) {
        bg = RED;
    } else if (any_lo) {
        bg = YELLOW;
    } else if (any_err) {
        bg = MAGENTA;
    }
    uint16_t fg = WHITE;
    if (bg == YELLOW) {
        fg = BLACK;     // white text is hard to read on yellow
    }

    LCD_DrawFillRectangle(0, ROW_BANNER, SCR_W - 1, ROW_BANNER + BANNER_H, bg);

    if (!any_hi && !any_lo && !any_err) {
        LCD_DrawString(10, ROW_BANNER + 30, fg, bg, "Everything in range", 16, 1);
        return;
    }

    int y = ROW_BANNER + 6;
    for (int ch = 0; ch < CH_COUNT; ch++) {
        const char *msg = NULL;
        if (st[ch] == SENSOR_HIGH)       msg = "ABOVE range!";
        else if (st[ch] == SENSOR_LOW)   msg = "BELOW range!";
        else if (st[ch] == SENSOR_ERROR) msg = "sensor error";
        if (!msg) continue;
        snprintf(line, sizeof line, "%s %s", channel_long[ch], msg);
        LCD_DrawString(10, y, fg, bg, line, 16, 1);
        y += 22;
    }
}

// ---------------- ranges page ----------------

void ui_draw_thresholds(const settings_t *s) {
    char line[40], lo[12], hi[12];
    LCD_Clear(BLACK);
    draw_title("Ranges");

    for (int ch = 0; ch < CH_COUNT; ch++) {
        int y = ROW_CH0 + ch * CH_SPACING;
        fmtv(lo, sizeof lo, ch, s->r[ch].low);
        fmtv(hi, sizeof hi, ch, s->r[ch].high);
        LCD_DrawString(10, y, WHITE, BLACK, channel_long[ch], 16, 0);
        snprintf(line, sizeof line, "  %s - %s %s", lo, hi, channel_unit[ch]);
        LCD_DrawString(10, y + 20, GRAY, BLACK, line, 16, 0);
    }

    LCD_DrawString(10, ROW_BANNER,      GREEN,  BLACK, "Slow green  = in range", 16, 0);
    LCD_DrawString(10, ROW_BANNER + 22, RED,    BLACK, "Fast red    = above",    16, 0);
    LCD_DrawString(10, ROW_BANNER + 44, YELLOW, BLACK, "Fast yellow = below",    16, 0);
    draw_hint("B: back    A: setup");
}

// ---------------- setup pages ----------------

#define ROW_S_NAME     44
#define ROW_S_SUGGEST  68
#define ROW_S_NOW      92
#define ROW_S_PROMPT  122
#define ROW_INPUT     144
#define INPUT_H        30
#define ROW_S_MSG     182
#define ROW_S_KEYS    210

void ui_draw_setup(int step, int total, channel_t ch, bool is_high, float def) {
    char line[40], lo[12], hi[12], d[12];
    LCD_Clear(BLACK);

    snprintf(line, sizeof line, "Setup  %d/%d", step, total);
    draw_title(line);

    LCD_DrawString(10, ROW_S_NAME, WHITE, BLACK, channel_long[ch], 16, 0);

    fmtv(lo, sizeof lo, ch, suggested_range[ch].low);
    fmtv(hi, sizeof hi, ch, suggested_range[ch].high);
    snprintf(line, sizeof line, "Ideal: %s - %s %s", lo, hi, channel_unit[ch]);
    LCD_DrawString(10, ROW_S_SUGGEST, GREEN, BLACK, line, 16, 0);

    LCD_DrawString(10, ROW_S_NOW, GRAY, BLACK, "Now:   ...", 16, 0);

    if (is_high) {
        snprintf(line, sizeof line, "Enter HIGH limit (%s):", channel_unit[ch]);
    } else {
        snprintf(line, sizeof line, "Enter LOW limit (%s):", channel_unit[ch]);
    }
    LCD_DrawString(10, ROW_S_PROMPT, YELLOW, BLACK, line, 16, 0);

    LCD_DrawRectangle(8, ROW_INPUT, SCR_W - 9, ROW_INPUT + INPUT_H, WHITE);
    ui_setup_input("");

    fmtv(d, sizeof d, ch, def);
    LCD_DrawString(10, ROW_S_KEYS,      GRAY, BLACK, "0-9 digits   * = .", 16, 0);
    LCD_DrawString(10, ROW_S_KEYS + 20, GRAY, BLACK, "C = backspace", 16, 0);
    LCD_DrawString(10, ROW_S_KEYS + 40, GRAY, BLACK, "# = next", 16, 0);
    snprintf(line, sizeof line, "(# blank = %s)", d);
    LCD_DrawString(10, ROW_S_KEYS + 60, GRAY, BLACK, line, 16, 0);

    draw_hint("A: skip setup (keep current ranges)");
}

void ui_setup_live(channel_t ch, float value, bool ok) {
    char line[32], v[12];
    if (ok) {
        fmtv(v, sizeof v, ch, value);
        snprintf(line, sizeof line, "Now:   %s %s      ", v, channel_unit[ch]);
    } else {
        snprintf(line, sizeof line, "Now:   sensor error  ");
    }
    LCD_DrawString(10, ROW_S_NOW, GRAY, BLACK, line, 16, 0);
}

void ui_setup_input(const char *input) {
    char line[28];
    snprintf(line, sizeof line, "%-12s", input);
    LCD_DrawString(16, ROW_INPUT + 7, WHITE, BLACK, line, 16, 0);
}

void ui_setup_message(const char *msg, uint16_t color) {
    LCD_DrawFillRectangle(0, ROW_S_MSG, SCR_W - 1, ROW_S_MSG + 16, BLACK);
    if (msg) {
        LCD_DrawString(10, ROW_S_MSG, color, BLACK, msg, 16, 0);
    }
}

void ui_show_sd(const char *text, uint16_t color) {
    LCD_DrawFillRectangle(0, ROW_SD, SCR_W - 1, ROW_SD + 14, BLACK);
    LCD_DrawString(4, ROW_SD, color, BLACK, text, 12, 0);
}
