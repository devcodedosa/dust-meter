#include <stdio.h>
#include <unistd.h>
#include <sys/select.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "i2c_scan.h"
#include "sht30.h"
#include "oled.h"
#include "gpio_test.h"
#include "lib.h"
#include "display.h"

#include "d9_sensor.h"

#define D9_READ_BUFFER_SIZE  64

static const char *TAG = "BOARD_TEST";

#define I2C_SDA_GPIO   8
#define I2C_SCL_GPIO   9


/* Test function declarations */
static void test_i2c(void);
static void test_oled(void);
static void test_sht30(void);
static void test_d9(void);

static i2c_master_bus_handle_t i2c_bus;
sht30_t sensor;

static esp_err_t i2c_init(void)
{
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA_GPIO,
        .scl_io_num = I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,
    };

    return i2c_new_master_bus(&bus_config, &i2c_bus);
}

/*
 * 2초 동안 키 입력 확인
 * Enter 입력 시 true 반환
 * 입력이 없으면 false 반환
 */



/* Wait for USB Serial/JTAG input */
static int console_getchar(void)
{
    while (1)
    {
        int ch = getchar();

        if (ch != EOF)
        {
            return ch;
        }

        /* Clear EOF state after non-blocking read */
        clearerr(stdin);

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* Display main menu */
static void show_menu(void)
{
    printf("\n");
    printf("======================================\n");
    printf("    ESP32-S3 Dust Meter BOARD TEST\n");
    printf("======================================\n");
    printf("\n");

    printf("  1. GPIO LED TEST\n");
    printf("  2. I2C SCAN\n");
    printf("  3. OLED TEST\n");
    printf("  4. SHT30 TEST\n");
    printf("  5. D9 SENSOR TEST\n");
    printf("  6. GPIO ALL TEST\n");
    printf("  7. GPIO BUZZER TEST\n");
    printf("\n");

    printf("  0. EXIT / MAIN MENU\n");
    printf("\n");

    printf("Select Menu: ");
    fflush(stdout);
}


/* I2C test */
static void test_i2c(void)
{
    ESP_LOGI(TAG, "I2C SCAN");
    i2c_scan_test(i2c_bus);

}

/* OLED test */
static void test_oled(void)
{
    ESP_LOGI(TAG, "OLED TEST");
#ifdef TEST_CODE         
    /* OLED 테스트 패턴 출력 */
    ESP_ERROR_CHECK(oled_test_pattern());
#elif OLED_TEST
    oled_clear();

    oled_draw_string(0, 0, "ESP32-S3 TEST");
    oled_draw_string(0, 16, "OLED DISPLAY");

    oled_draw_string(0, 32, "TEMP: 25 C");
    oled_draw_string(0, 48, "HUMI: 60 %");

    oled_display();

    while (1) {
        //vTaskDelay(pdMS_TO_TICKS(1000));

         /* 2초 동안 대기하면서 Enter 입력 확인 */
        if (wait_for_enter(2000)) {
            ESP_LOGI(TAG, "Leaving OLED test");
            break;
        }
    }
#else
    display_init();

    display_data_t data = {
        .temperature = 25.4f,
        .humidity = 48.0f,
        .pm25 = 18,
        .sensor_ok = true
    };

    while (1) {

        display_update(&data);

        vTaskDelay(pdMS_TO_TICKS(3000));

        data.pm25 = 42;
        data.temperature = 26.1f;
        data.humidity = 52.0f;

        display_update(&data);

        vTaskDelay(pdMS_TO_TICKS(3000));

        data.pm25 = 85;
        data.temperature = 27.2f;
        data.humidity = 58.0f;

        display_update(&data);

        vTaskDelay(pdMS_TO_TICKS(3000));

        data.pm25 = 12;
        data.temperature = 24.8f;
        data.humidity = 45.0f;

        /* 2초 동안 대기하면서 Enter 입력 확인 */
        if (wait_for_enter(2000)) {
            ESP_LOGI(TAG, "Leaving OLED test");
            break;
        }
    }

#endif

}

/* SHT30 test */
static void test_sht30(void)
{
    ESP_LOGI(TAG, "SHT30 TEST");
    ESP_LOGI(TAG, "Press ENTER to exit.");

    esp_err_t ret; 

    while (1) {

        float temperature = 0.0f;
        float humidity = 0.0f;

        ret = sht30_read(
            &sensor,
            &temperature,
            &humidity
        );

        if (ret == ESP_OK) {
            ESP_LOGI(TAG,
                     "T: %.2f C / H: %.2f %%RH",
                     temperature,
                     humidity);
        } else {
            ESP_LOGW(TAG, "SHT30 read failed");
        }

        /* 2초 동안 대기하면서 Enter 입력 확인 */
        if (wait_for_enter(2000)) {
            ESP_LOGI(TAG, "Leaving SHT30 test");
            break;
        }
    }
}

/* D9 sensor test */
static void test_d9(void)
{
    ESP_LOGI(TAG, "D9 SENSOR TEST");
    //printf("D9 sensor test is not implemented yet.\n");
    ESP_LOGI(TAG, "Waiting for sensor data...");

    uint8_t rx_buffer[D9_READ_BUFFER_SIZE];

    ESP_LOGI(TAG, "D9 sensor test start");

    d9_sensor_data_t sensor_data;

    while (1)
    {

#ifdef D9_SENSOR_TEST
        int rx_len = d9_sensor_read(
            rx_buffer,
            sizeof(rx_buffer),
            1000
        );

        if (rx_len > 0)
        {
            ESP_LOGI(TAG, "Received %d bytes", rx_len);

            /* Print received data in HEX */
            ESP_LOG_BUFFER_HEX(
                TAG,
                rx_buffer,
                rx_len
            );
        }
        else if (rx_len == 0)
        {
            ESP_LOGW(TAG, "No UART data received");
        }
        else
        {
            ESP_LOGE(TAG, "UART read error");
        }

        vTaskDelay(pdMS_TO_TICKS(100));
#else
        esp_err_t ret = d9_sensor_read_frame(
            &sensor_data,
            2000
        );

        if (ret == ESP_OK)
        {
            ESP_LOGI(TAG,
                     "PM1.0  : %u ug/m3",
                     sensor_data.pm1_0_atm);

            ESP_LOGI(TAG,
                     "PM2.5  : %u ug/m3",
                     sensor_data.pm2_5_atm);

            ESP_LOGI(TAG,
                     "PM10   : %u ug/m3",
                     sensor_data.pm10_atm);

            ESP_LOGI(TAG,
                     "--------------------------------");
        }
        else if (ret == ESP_ERR_TIMEOUT)
        {
            ESP_LOGW(TAG, "Sensor read timeout");
        }
        else
        {
            ESP_LOGW(TAG,
                     "Sensor frame error: %s",
                     esp_err_to_name(ret));
        }

        //vTaskDelay(pdMS_TO_TICKS(100));

         /* 1초 동안 대기하면서 Enter 입력 확인 */
        if (wait_for_enter(1000)) {
            ESP_LOGI(TAG, "Leaving D9 Sensor test");
            break;
        }
    
    
#endif
    }
}

/* Menu handler */
static void process_menu(int selection)
{
    switch (selection)
    {
        case 1:
            gpio_test_led();
            break;

        case 2:
            test_i2c();
            break;

        case 3:
            test_oled();
            break;

        case 4:
            test_sht30();
            break;

        case 5:
            test_d9();
            break;

        case 6:
            gpio_test_all();
            break;

        case 7:
            gpio_test_buzzer();
            break;

        case 0:
            printf("Returning to main menu...\n");
            break;

        default:
            printf("Invalid selection.\n");
            break;
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "Board Test Firmware Started");

    /* I2C 초기화 */
    ESP_ERROR_CHECK(i2c_init());

    /* OLED 초기화 */
    ESP_ERROR_CHECK(oled_init(i2c_bus));

    /* SHT30 초기화 */
    ESP_ERROR_CHECK(sht30_init(
        i2c_bus,
        &sensor,
        SHT30_I2C_ADDR_DEFAULT
    ));

    /* GPIO test init */
    ESP_ERROR_CHECK(gpio_test_init());

     /* Initialize D9 sensor */
    ESP_ERROR_CHECK(d9_sensor_init());
    

    while (1)
    {
        show_menu();

        /* Wait for user input */
        int ch = console_getchar();

        /* Ignore Enter */
        if (ch == '\r' || ch == '\n')
        {
            continue;
        }

        printf("%c\n", ch);

        if (ch >= '0' && ch <= '9')
        {
            process_menu(ch - '0');
        }
        else
        {
            printf("Invalid input. Please select 0~9.\n");
        }

        vTaskDelay(pdMS_TO_TICKS(300));
    }
}
