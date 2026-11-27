idf_component_register(
    SRCS 
        "main.c"
        "lib.c"
        "../i2c/i2c_scan.c"
        "../sht30/sht30.c"
        "../oled/oled.c"
        "../gpio/gpio_test.c"
        "../display/display.c"
        "../d9_sensor/d9_sensor.c"
                    
    INCLUDE_DIRS 
        "."
        "../i2c/"
        "../sht30/"
        "../oled/"
        "../gpio/"
        "../display/"
        "../d9_sensor/"

    REQUIRES
        esp_driver_i2c
        esp_driver_gpio
        esp_driver_ledc
        esp_driver_uart
        
)
