#include <stdio.h>

#include "display_ui.h"
#include "oled.h"

void display_ui_draw_main(const display_data_t *data)
{
    char buffer[32];

    // 화면 초기화
    oled_clear();

    // 상단 제목
    oled_draw_string(0, 0, "AIR QUALITY");

    // PM2.5 측정값
    snprintf(buffer, sizeof(buffer), "PM2.5: %.1f", data->pm25);
    oled_draw_string(0, 16, buffer);

    // PM10 측정값
    snprintf(buffer, sizeof(buffer), "PM10 : %.1f", data->pm10);
    oled_draw_string(0, 28, buffer);

    // 온도
    snprintf(buffer, sizeof(buffer), "T: %.1f C", data->temperature);
    oled_draw_string(0, 44, buffer);

    // 습도
    snprintf(buffer, sizeof(buffer), "H: %.1f %%", data->humidity);
    oled_draw_string(70, 44, buffer);

    // OLED 버퍼 전송
    oled_display();
}