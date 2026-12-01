// sd_logger.c - writes the readings to DATA.CSV on the SD card
//
// Uses ChaN's FatFs library (lib/FatFs). The functions used here are all from
// the FatFs docs: http://elm-chan.org/fsw/ff/
//   f_mount  http://elm-chan.org/fsw/ff/doc/mount.html
//   f_open   http://elm-chan.org/fsw/ff/doc/open.html
//   f_lseek  http://elm-chan.org/fsw/ff/doc/lseek.html  (seek to the end = append)
//   f_write  http://elm-chan.org/fsw/ff/doc/write.html
//   f_sync   http://elm-chan.org/fsw/ff/doc/sync.html
// Started from our teammate's version of this file.

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "ff.h"
#include "storage/sd_logger.h"

#define LOG_FILE_NAME "DATA.CSV"

static FATFS    filesystem;
static FIL      log_file;
static bool     mounted = false;
static bool     file_opened = false;
static uint32_t rows = 0;

static bool write_string(const char *text) {
    UINT written = 0;
    UINT length = strlen(text);
    FRESULT res = f_write(&log_file, text, length, &written);
    return res == FR_OK && written == length;
}

bool sd_logger_init(void) {
    sd_logger_close();      // start clean in case this is a retry
    rows = 0;

    if (f_mount(&filesystem, "", 1) != FR_OK) {
        printf("sd: mount failed (no card / not FAT32?)\n");
        return false;
    }
    mounted = true;

    // open the file, or make it if it isn't there
    if (f_open(&log_file, LOG_FILE_NAME, FA_WRITE | FA_OPEN_ALWAYS) != FR_OK) {
        printf("sd: can't open %s\n", LOG_FILE_NAME);
        sd_logger_close();
        return false;
    }
    file_opened = true;

    // jump to the end so we add to the file instead of overwriting it
    if (f_lseek(&log_file, f_size(&log_file)) != FR_OK) {
        sd_logger_close();
        return false;
    }

    if (f_size(&log_file) == 0) {
        // brand new file: write the column names first
        const char *header = "time_ms,temp_c,rh_pct,light_lx,avg5_temp_c,avg5_rh_pct,avg5_light_lx,"
                             "temp_status,rh_status,light_status\r\n";
        if (!write_string(header) || f_sync(&log_file) != FR_OK) {
            sd_logger_close();
            return false;
        }
    } else {
        // file already has data: mark where this run starts
        if (!write_string("# new session\r\n")) {
            sd_logger_close();
            return false;
        }
    }

    printf("sd: logging to %s\n", LOG_FILE_NAME);
    return true;
}

bool sd_logger_log(const sensor_log_record_t *r) {
    if (!file_opened || r == NULL) {
        return false;
    }

    char line[160];
    int length = snprintf(line, sizeof(line), "%lu,%.2f,%.2f,%.0f,%.2f,%.2f,%.0f,%s,%s,%s\r\n",
                          (unsigned long)r->timestamp_ms,
                          r->temp, r->humidity, r->light,
                          r->avg_temp, r->avg_humidity, r->avg_light,
                          r->temp_status, r->humidity_status, r->light_status);
    if (length < 0 || length >= (int)sizeof(line)) {
        return false;   // line didn't fit
    }
    if (!write_string(line)) {
        return false;
    }
    rows++;
    return true;
}

// FatFs buffers writes in RAM, f_sync actually puts them on the card
bool sd_logger_sync(void) {
    if (!file_opened) {
        return false;
    }
    return f_sync(&log_file) == FR_OK;
}

bool sd_logger_close(void) {
    bool ok = true;
    if (file_opened) {
        if (f_close(&log_file) != FR_OK) {   // f_close syncs too
            ok = false;
        }
        file_opened = false;
    }
    if (mounted) {
        f_mount(NULL, "", 0);   // unmount
        mounted = false;
    }
    return ok;
}

bool sd_logger_ready(void) {
    return file_opened;
}

uint32_t sd_logger_rows(void) {
    return rows;
}
