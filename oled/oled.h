#ifndef OLED_H
#define OLED_H

#include "esp_err.h"
#include "driver/i2c_master.h"

#define OLED_I2C_ADDR       0x3C
#define OLED_WIDTH          128
#define OLED_HEIGHT         64

#define OLED_BUFFER_SIZE (OLED_WIDTH * OLED_HEIGHT / 8)


/**
 * @brief OLED 초기화
 *
 * @param i2c_bus 기존에 생성한 I2C 버스 핸들
 */
esp_err_t oled_init(i2c_master_bus_handle_t i2c_bus);

/**
 * @brief OLED 화면 전체 지우기
 */
esp_err_t oled_clear(void);

/**
 * @brief OLED 테스트 패턴 출력
 */
esp_err_t oled_test_pattern(void);

// 기본 제어
esp_err_t oled_display(void);
esp_err_t oled_test_pattern(void);

// 화면 제어
void oled_fill(bool color);
void oled_invert(bool enable);

// 픽셀 출력
void oled_draw_pixel(uint8_t x, uint8_t y, bool color);

// 문자 및 문자열 출력
void oled_draw_char(uint8_t x, uint8_t y, char c);
void oled_draw_string(uint8_t x, uint8_t y, const char *str);

// 숫자 출력
void oled_draw_number(uint8_t x, uint8_t y, int number);

// 전원 제어
esp_err_t oled_power(bool enable);

// 확대 문자 출력
void oled_draw_char_size(
    uint8_t x, uint8_t y,
    char c, uint8_t scale
);

void oled_draw_string_size(
    uint8_t x, uint8_t y,
    const char *str, uint8_t scale
);

// 그래픽 출력
void oled_draw_line(
    uint8_t x0, uint8_t y0,
    uint8_t x1, uint8_t y1,
    bool color
);

void oled_draw_rect(
    uint8_t x, uint8_t y,
    uint8_t width, uint8_t height,
    bool color
);

void oled_fill_rect(
    uint8_t x, uint8_t y,
    uint8_t width, uint8_t height,
    bool color
);



#endif
