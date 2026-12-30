idf_component_register(
    SRCS
        "src/esp32_i2c.c"

    INCLUDE_DIRS
        "include"

    REQUIRES
        hw_device
        hw_interface
        esp_driver_i2c
        esp_driver_gpio
)
