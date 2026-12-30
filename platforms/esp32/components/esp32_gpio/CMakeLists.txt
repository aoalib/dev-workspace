idf_component_register(
    SRCS
        "src/esp32_gpio.c"

    INCLUDE_DIRS
        "include"

    REQUIRES
        hw_device
        hw_interface
        esp_driver_gpio
)
