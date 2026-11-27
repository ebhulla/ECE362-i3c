#ifndef BH1750_H
#define BH1750_H

#include <stdbool.h>
#include "hardware/i2c.h"

typedef enum {
    BH1750_OK,
    BH1750_ERR_NO_ACK,   // write got no ACK (wrong address / wiring)
    BH1750_ERR_READ      // read failed
} bh1750_status_t;

// sets up i2c1 on BH1750_SDA/SCL, powers the sensor on and starts
// continuous high-res mode. first valid reading is ready ~180 ms later.
bh1750_status_t bh1750_init(void);

// reads the latest measurement in lux
bh1750_status_t bh1750_read(float *lux);

#endif