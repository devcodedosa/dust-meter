
#include "oled.h"

#include <stdio.h>
#include <string.h>

#include "esp_log.h"

static const char *TAG = "OLED";

static i2c_master_dev_handle_t oled_dev;

static uint8_t oled_buffer[OLED_BUFFER_SIZE];

/* 5x7 ASCII Font
 * 지원 범위: ASCII 32 ~ 126
 */
static const uint8_t font5x7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, // Space
    {0x00,0x00,0x5F,0x00,0x00}, // !
    {0x00,0x07,0x00,0x07,0x00}, // "
    {0x14,0x7F,0x14,0x7F,0x14}, // #
    {0x24,0x2A,0x7F,0x2A,0x12}, // $
    {0x23,0x13,0x08,0x64,0x62}, // %
    {0x36,0x49,0x55,0x22,0x50}, // &
    {0x00,0x05,0x03,0x00,0x00}, // '
    {0x00,0x1C,0x22,0x41,0x00}, // (
    {0x00,0x41,0x22,0x1C,0x00}, // )
    {0x14,0x08,0x3E,0x08,0x14}, // *
    {0x08,0x08,0x3E,0x08,0x08}, // +
    {0x00,0x50,0x30,0x00,0x00}, // ,
    {0x08,0x08,0x08,0x08,0x08}, // -
    {0x00,0x60,0x60,0x00,0x00}, // .
    {0x20,0x10,0x08,0x04,0x02}, // /

    {0x3E,0x51,0x49,0x45,0x3E}, // 0
    {0x00,0x42,0x7F,0x40,0x00}, // 1
    {0x42,0x61,0x51,0x49,0x46}, // 2
    {0x21,0x41,0x45,0x4B,0x31}, // 3
    {0x18,0x14,0x12,0x7F,0x10}, // 4
    {0x27,0x45,0x45,0x45,0x39}, // 5
    {0x3C,0x4A,0x49,0x49,0x30}, // 6
    {0x01,0x71,0x09,0x05,0x03}, // 7
    {0x36,0x49,0x49,0x49,0x36}, // 8
    {0x06,0x49,0x49,0x29,0x1E}, // 9

    {0x00,0x36,0x36,0x00,0x00}, // :
    {0x00,0x56,0x36,0x00,0x00}, // ;
    {0x08,0x14,0x22,0x41,0x00}, // <
    {0x14,0x14,0x14,0x14,0x14}, // =
    {0x00,0x41,0x22,0x14,0x08}, // >
    {0x02,0x01,0x51,0x09,0x06}, // ?

    {0x32,0x49,0x79,0x41,0x3E}, // @

    {0x7E,0x11,0x11,0x11,0x7E}, // A
    {0x7F,0x49,0x49,0x49,0x36}, // B
    {0x3E,0x41,0x41,0x41,0x22}, // C
    {0x7F,0x41,0x41,0x22,0x1C}, // D
    {0x7F,0x49,0x49,0x49,0x41}, // E
    {0x7F,0x09,0x09,0x09,0x01}, // F
    {0x3E,0x41,0x49,0x49,0x7A}, // G
    {0x7F,0x08,0x08,0x08,0x7F}, // H
    {0x00,0x41,0x7F,0x41,0x00}, // I
    {0x20,0x40,0x41,0x3F,0x01}, // J
    {0x7F,0x08,0x14,0x22,0x41}, // K
    {0x7F,0x40,0x40,0x40,0x40}, // L
    {0x7F,0x02,0x0C,0x02,0x7F}, // M
    {0x7F,0x04,0x08,0x10,0x7F}, // N
    {0x3E,0x41,0x41,0x41,0x3E}, // O
    {0x7F,0x09,0x09,0x09,0x06}, // P
    {0x3E,0x41,0x51,0x21,0x5E}, // Q
    {0x7F,0x09,0x19,0x29,0x46}, // R
    {0x46,0x49,0x49,0x49,0x31}, // S
    {0x01,0x01,0x7F,0x01,0x01}, // T
    {0x3F,0x40,0x40,0x40,0x3F}, // U
    {0x1F,0x20,0x40,0x20,0x1F}, // V
    {0x3F,0x40,0x38,0x40,0x3F}, // W
    {0x63,0x14,0x08,0x14,0x63}, // X
    {0x07,0x08,0x70,0x08,0x07}, // Y
    {0x61,0x51,0x49,0x45,0x43}, // Z
};

/* OLED 명령 전송 */
static esp_err_t oled_write_command(
    const uint8_t *commands,
    size_t length)
{
    uint8_t buffer[32];

    if (length + 1 > sizeof(buffer)) {
        return ESP_ERR_INVALID_SIZE;
    }

    buffer[0] = 0x00;
    memcpy(&buffer[1], commands, length);

    return i2c_master_transmit(
        oled_dev, buffer, length + 1, 1000);
}

/* OLED 데이터 전송 */
static esp_err_t oled_write_data(
    const uint8_t *data,
    size_t length)
{
    uint8_t buffer[129];

    if (length > 128) {
        return ESP_ERR_INVALID_SIZE;
    }

    buffer[0] = 0x40;
    memcpy(&buffer[1], data, length);

    return i2c_master_transmit(
        oled_dev, buffer, length + 1, 1000);
}

/* OLED 초기화 */
esp_err_t oled_init(i2c_master_bus_handle_t i2c_bus)
{
    if (i2c_bus == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret;

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = OLED_I2C_ADDR,
        .scl_speed_hz = 400000,
    };

    ret = i2c_master_bus_add_device(
        i2c_bus, &dev_config, &oled_dev);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add I2C device: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    const uint8_t init_commands[] = {
        0xAE,
        0xD5, 0x80,
        0xA8, 0x3F,
        0xD3, 0x00,
        0x40,
        0x8D, 0x14,
        0x20, 0x00,
        0xA1,
        0xC8,
        0xDA, 0x12,
        0x81, 0x7F,
        0xD9, 0xF1,
        0xDB, 0x40,
        0xA4,
        0xA6,
        0xAF
    };

    ret = oled_write_command(
        init_commands, sizeof(init_commands));

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "OLED initialization failed");
        return ret;
    }

    memset(oled_buffer, 0, sizeof(oled_buffer));

    ESP_LOGI(TAG, "OLED initialized (0x%02X)",
             OLED_I2C_ADDR);

    return oled_display();
}

/* 픽셀 출력 */
void oled_draw_pixel(uint8_t x, uint8_t y, bool color)
{
    if (x >= OLED_WIDTH || y >= OLED_HEIGHT) {
        return;
    }

    uint16_t index = x + (y / 8) * OLED_WIDTH;
    uint8_t bit = 1 << (y % 8);

    if (color) {
        oled_buffer[index] |= bit;
    } else {
        oled_buffer[index] &= ~bit;
    }
}

/* 화면 전체 채우기 */
void oled_fill(bool color)
{
    memset(oled_buffer,
           color ? 0xFF : 0x00,
           sizeof(oled_buffer));
}

/* 화면 전송 */
esp_err_t oled_display(void)
{
    const uint8_t set_address[] = {
        0x21, 0x00, OLED_WIDTH - 1,
        0x22, 0x00, (OLED_HEIGHT / 8) - 1
    };

    esp_err_t ret = oled_write_command(
        set_address, sizeof(set_address));

    if (ret != ESP_OK) {
        return ret;
    }

    for (int page = 0; page < OLED_HEIGHT / 8; page++) {
        ret = oled_write_data(
            &oled_buffer[page * OLED_WIDTH],
            OLED_WIDTH);

        if (ret != ESP_OK) {
            return ret;
        }
    }

    return ESP_OK;
}

/* 화면 지우기 */
esp_err_t oled_clear(void)
{
    oled_fill(false);
    return oled_display();
}

/* 화면 반전 */
void oled_invert(bool enable)
{
    const uint8_t command = enable ? 0xA7 : 0xA6;
    oled_write_command(&command, 1);
}

/* 전원 제어 */
esp_err_t oled_power(bool enable)
{
    const uint8_t command = enable ? 0xAF : 0xAE;
    return oled_write_command(&command, 1);
}

/* 문자 출력 */
void oled_draw_char(uint8_t x, uint8_t y, char c)
{
    if (c < 32 || c > 90) {
        return;
    }

    const uint8_t *font = font5x7[c - 32];

    for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {
            bool pixel = (font[col] >> row) & 0x01;

            oled_draw_pixel(
                x + col, y + row, pixel);
        }
    }
}

/* 문자열 출력 */
void oled_draw_string(
    uint8_t x,
    uint8_t y,
    const char *str)
{
    if (str == NULL) {
        return;
    }

    while (*str) {
        if (*str == '\n') {
            x = 0;
            y += 8;
            str++;
            continue;
        }

        oled_draw_char(x, y, *str);

        x += 6;
        str++;

        if (x + 5 >= OLED_WIDTH) {
            break;
        }
    }
}

/* 숫자 출력 */
void oled_draw_number(
    uint8_t x,
    uint8_t y,
    int number)
{
    char buffer[16];

    snprintf(buffer, sizeof(buffer), "%d", number);

    oled_draw_string(x, y, buffer);
}

/* 테스트 패턴 */
esp_err_t oled_test_pattern(void)
{
    oled_fill(false);

    for (int y = 0; y < OLED_HEIGHT; y += 2) {
        for (int x = 0; x < OLED_WIDTH; x++) {
            oled_draw_pixel(x, y, true);
        }
    }

    ESP_LOGI(TAG, "OLED test pattern displayed");

    return oled_display();
}



/* 확대 문자 출력 */
void oled_draw_char_size(
    uint8_t x,
    uint8_t y,
    char c,
    uint8_t scale)
{
    if (scale == 0 || scale > 4) {
        return;
    }

    if (c < 32 || c > 90) {
        return;
    }

    const uint8_t *font = font5x7[c - 32];

    for (int col = 0; col < 5; col++) {
        for (int row = 0; row < 7; row++) {

            bool pixel = (font[col] >> row) & 0x01;

            if (pixel) {
                for (int dx = 0; dx < scale; dx++) {
                    for (int dy = 0; dy < scale; dy++) {

                        oled_draw_pixel(
                            x + col * scale + dx,
                            y + row * scale + dy,
                            true
                        );
                    }
                }
            }
        }
    }
}

/* 확대 문자열 출력 */
void oled_draw_string_size(
    uint8_t x,
    uint8_t y,
    const char *str,
    uint8_t scale)
{
    if (str == NULL || scale == 0 || scale > 4) {
        return;
    }

    while (*str) {

        oled_draw_char_size(x, y, *str, scale);

        x += 6 * scale;
        str++;

        if (x + 5 * scale >= OLED_WIDTH) {
            break;
        }
    }
}

/* 직선 출력 - Bresenham 알고리즘 */
void oled_draw_line(
    uint8_t x0,
    uint8_t y0,
    uint8_t x1,
    uint8_t y1,
    bool color)
{
    int dx = (x1 > x0) ? x1 - x0 : x0 - x1;
    int dy = (y1 > y0) ? y1 - y0 : y0 - y1;

    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;

    int err = dx - dy;

    while (1) {

        oled_draw_pixel(x0, y0, color);

        if (x0 == x1 && y0 == y1) {
            break;
        }

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }

        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/* 사각형 테두리 */
void oled_draw_rect(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    bool color)
{
    if (width == 0 || height == 0) {
        return;
    }

    oled_draw_line(
        x, y,
        x + width - 1, y,
        color
    );

    oled_draw_line(
        x, y + height - 1,
        x + width - 1, y + height - 1,
        color
    );

    oled_draw_line(
        x, y,
        x, y + height - 1,
        color
    );

    oled_draw_line(
        x + width - 1, y,
        x + width - 1, y + height - 1,
        color
    );
}

/* 채워진 사각형 */
void oled_fill_rect(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t height,
    bool color)
{
    if (width == 0 || height == 0) {
        return;
    }

    for (int dy = 0; dy < height; dy++) {
        for (int dx = 0; dx < width; dx++) {

            oled_draw_pixel(
                x + dx,
                y + dy,
                color
            );
        }
    }
}
