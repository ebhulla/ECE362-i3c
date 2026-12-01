#ifndef SD_LOGGER_H
#define SD_LOGGER_H

#include <stdint.h>
#include <stdbool.h>

// one row of DATA.CSV
typedef struct {
    uint32_t timestamp_ms;   // ms since boot
    float    temp;           // C
    float    humidity;       // %RH
    float    light;          // lux
    float    avg_temp;       // average of the last 5 readings
    float    avg_humidity;
    float    avg_light;
    const char *temp_status;     // "OK" / "HIGH" / "LOW" / "ERR"
    const char *humidity_status;
    const char *light_status;
} sensor_log_record_t;

bool sd_logger_init(void);                               // mount + open DATA.CSV
bool sd_logger_log(const sensor_log_record_t *record);   // append one row
bool sd_logger_sync(void);                               // flush to the card
bool sd_logger_close(void);
bool sd_logger_ready(void);                              // true if mounted and file open
uint32_t sd_logger_rows(void);                           // rows written since init

#endif
