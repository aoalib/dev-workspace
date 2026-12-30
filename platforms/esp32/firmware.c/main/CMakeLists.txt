idf_component_register(
    SRCS
        "app.c"
        "main.c"
        "app_tasks.c"
        "relay.c"

    INCLUDE_DIRS
        "."

    REQUIRES
        hw_device
        hw_interface
        modbus
        rs485
        esp32_uart
        esp32_i2c
        esp32_gpio
        esp_timer
        esp_driver_gpio
        esp_driver_uart
        esp_driver_i2c
)

