idf_component_register(
    SRCS
        "src/esp32_uart.c"

    INCLUDE_DIRS
        "include"

    REQUIRES
        hw_device
        hw_interface
        esp_driver_uart
)
