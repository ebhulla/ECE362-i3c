#ifndef UI_H
#define UI_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_data.h"

void ui_init(void);

// ---- monitor page ----
void ui_draw_monitor(const settings_t *s);
// readings + averages of the last AVG_WINDOW readings + alarm banner
void ui_update_monitor(const readings_t *r, const sensor_status_t st[CH_COUNT],
                       const avg_t avg[CH_COUNT]);
// one line at the bottom of the monitor page (SD card status)
void ui_show_sd(const char *text, uint16_t color);

// ---- ranges page (B in monitor mode) ----
void ui_draw_thresholds(const settings_t *s);

// ---- setup pages ----
// step/total = which field, is_high = entering the high limit (else low),
// def = value used if the user presses # with nothing typed
void ui_draw_setup(int step, int total, channel_t ch, bool is_high, float def);
// live "Now:" reading on the setup page
void ui_setup_live(channel_t ch, float value, bool ok);
void ui_setup_input(const char *input);
void ui_setup_message(const char *msg, uint16_t color);   // NULL clears

#endif
