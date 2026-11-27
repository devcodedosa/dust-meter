#include "d9_sensor.h"

#include <string.h>

#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define D9_UART_PORT       UART_NUM_1
#define D9_UART_TX_PIN     GPIO_NUM_17
#define D9_UART_RX_PIN     GPIO_NUM_18

#define D9_UART_BAUDRATE   9600

#define D9_FRAME_HEADER1   0x42
#define D9_FRAME_HEADER2   0x4D

#define D9_FRAME_LENGTH    32
#define D9_DATA_LENGTH     28

#define D9_RX_BUFFER_SIZE  2048

static const char *TAG = "D9_SENSOR";


/* Convert two bytes to uint16_t */
static uint16_t get_u16(const uint8_t *data)
{
    return ((uint16_t)data[0] << 8) | data[1];
}


/* Initialize UART */
esp_err_t d9_sensor_init(void)
{
    uart_config_t uart_config = {
        .baud_rate = D9_UART_BAUDRATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(
        uart_param_config(D9_UART_PORT, &uart_config)
    );

    ESP_ERROR_CHECK(
        uart_set_pin(
            D9_UART_PORT,
            D9_UART_TX_PIN,
            D9_UART_RX_PIN,
            UART_PIN_NO_CHANGE,
            UART_PIN_NO_CHANGE
        )
    );

    ESP_ERROR_CHECK(
        uart_driver_install(
            D9_UART_PORT,
            D9_RX_BUFFER_SIZE,
            0,
            0,
            NULL,
            0
        )
    );

    uart_flush_input(D9_UART_PORT);

    ESP_LOGI(TAG, "D9 UART initialized");
    ESP_LOGI(TAG, "UART1 TX=%d RX=%d",
             D9_UART_TX_PIN,
             D9_UART_RX_PIN);

    return ESP_OK;
}

int d9_sensor_read(uint8_t *data,
                   size_t max_len,
                   uint32_t timeout_ms)
{
    if (data == NULL || max_len == 0) {
        return -1;
    }

    return uart_read_bytes(
        D9_UART_PORT,
        data,
        max_len,
        pdMS_TO_TICKS(timeout_ms)
    );
}


/* Read one valid sensor frame */
esp_err_t d9_sensor_read_frame(
    d9_sensor_data_t *data,
    uint32_t timeout_ms)
{
    if (data == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t frame[D9_FRAME_LENGTH];

    int index = 0;
    int header_state = 0;

    TickType_t start_tick = xTaskGetTickCount();
    TickType_t timeout_ticks = pdMS_TO_TICKS(timeout_ms);

    while (1)
    {
        TickType_t elapsed =
            xTaskGetTickCount() - start_tick;

        if (elapsed >= timeout_ticks) {
            return ESP_ERR_TIMEOUT;
        }

        TickType_t remaining = timeout_ticks - elapsed;

        uint8_t byte;

        int len = uart_read_bytes(
            D9_UART_PORT,
            &byte,
            1,
            remaining
        );

        if (len <= 0) {
            return ESP_ERR_TIMEOUT;
        }

        /* Search frame header: 42 4D */
        if (header_state == 0)
        {
            if (byte == D9_FRAME_HEADER1) {
                header_state = 1;
            }

            continue;
        }

        if (header_state == 1)
        {
            if (byte == D9_FRAME_HEADER2)
            {
                frame[0] = D9_FRAME_HEADER1;
                frame[1] = D9_FRAME_HEADER2;

                index = 2;
                header_state = 2;
            }
            else if (byte != D9_FRAME_HEADER1)
            {
                header_state = 0;
            }

            continue;
        }

        /* Collect remaining frame bytes */
        frame[index++] = byte;

        if (index < D9_FRAME_LENGTH) {
            continue;
        }

        header_state = 0;
        index = 0;

        /* Check frame length */
        uint16_t frame_length = get_u16(&frame[2]);

        if (frame_length != D9_DATA_LENGTH) {
            ESP_LOGW(TAG, "Invalid frame length: %u",
                     frame_length);
            return ESP_ERR_INVALID_SIZE;
        }

        /* Calculate checksum */
        uint16_t checksum = 0;

        for (int i = 0; i < D9_FRAME_LENGTH - 2; i++) {
            checksum += frame[i];
        }

        uint16_t received_checksum =
            get_u16(&frame[D9_FRAME_LENGTH - 2]);

        if (checksum != received_checksum) {
            ESP_LOGW(TAG,
                     "Checksum error: calculated=0x%04X received=0x%04X",
                     checksum,
                     received_checksum);

            return ESP_ERR_INVALID_CRC;
        }

        /* Parse particulate matter values */
        data->pm1_0_cf1  = get_u16(&frame[4]);
        data->pm2_5_cf1  = get_u16(&frame[6]);
        data->pm10_cf1   = get_u16(&frame[8]);

        data->pm1_0_atm  = get_u16(&frame[10]);
        data->pm2_5_atm  = get_u16(&frame[12]);
        data->pm10_atm   = get_u16(&frame[14]);

        return ESP_OK;
    }
}
