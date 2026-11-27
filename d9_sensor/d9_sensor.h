#ifndef D9_SENSOR_H
#define D9_SENSOR_H

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

esp_err_t d9_sensor_init(void);

int d9_sensor_read(uint8_t *data,
                   size_t max_len,
                   uint32_t timeout_ms);


typedef struct {
    uint16_t pm1_0_cf1;
    uint16_t pm2_5_cf1;
    uint16_t pm10_cf1;

    uint16_t pm1_0_atm;
    uint16_t pm2_5_atm;
    uint16_t pm10_atm;
} d9_sensor_data_t;

esp_err_t d9_sensor_read_frame(
    d9_sensor_data_t *data,
    uint32_t timeout_ms
);

#endif
