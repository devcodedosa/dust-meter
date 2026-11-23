
#include "display.h"
#include "oled.h"

#include <stdio.h>

#include "esp_log.h"

static const char *TAG = "DISPLAY";

static const char *get_air_quality(uint16_t pm25)
{
    if (pm25 <= 15) return "GOOD";
    if (pm25 <= 35) return "NORMAL";
    if (pm25 <= 75) return "BAD";

    return "VERY BAD";
}

esp_err_t display_init(void)
{
    ESP_LOGI(TAG, "Display initialized");

    return oled_clear();
}

esp_err_t display_update(const display_data_t *data)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    char buffer[20];

    oled_fill(false);

    // 상단 헤더
    oled_draw_string(0, 0, "AIR MONITOR");

    if (data->sensor_ok) {
        oled_draw_string(84, 0, "OK");
    } else {
        oled_draw_string(84, 0, "ERROR");
    }

    oled_draw_line(0, 9, 127, 9, true);

    // PM2.5 영역
    oled_draw_string(0, 12, "PM2.5");

    // 큰 숫자 출력
    snprintf(buffer, sizeof(buffer), "%u", data->pm25);

    oled_draw_string_size(0, 22, buffer, 3);

    // 단위
    oled_draw_string(43, 27, "UG/M3");

    // 공기질 상태 박스
    oled_draw_rect(83, 17, 44, 26, true);

    const char *quality = get_air_quality(data->pm25);

    oled_draw_string(88, 26, quality);

    // 하단 구분선
    oled_draw_line(0, 46, 127, 46, true);

    // 온도
    snprintf(buffer, sizeof(buffer), "T:%.1fC",
             (double)data->temperature);

    oled_draw_string(0, 52, buffer);

    // 습도
    snprintf(buffer, sizeof(buffer), "H:%.0f%%",
             (double)data->humidity);

    oled_draw_string(78, 52, buffer);

    return oled_display();
}

esp_err_t display_clear(void)
{
    return oled_clear();
}
