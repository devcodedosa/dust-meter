
#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>
#include <stdbool.h>

#include "esp_err.h"

typedef struct {
    float temperature;
    float humidity;
    uint16_t pm25;

    bool sensor_ok;
} display_data_t;

// UI 초기화
esp_err_t display_init(void);

// 메인 화면 출력
esp_err_t display_update(const display_data_t *data);

// 화면 지우기
esp_err_t display_clear(void);

#endif
