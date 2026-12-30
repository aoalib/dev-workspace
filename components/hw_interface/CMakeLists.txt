if(COMMAND idf_component_register)

    # ESP-IDF build
    idf_component_register(
        SRCS
            "interfaces/uart/hw_uart.c"
            "interfaces/i2c/hw_i2c.c"
            "interfaces/spi/hw_spi.c"
            "interfaces/gpio/hw_gpio.c"

        INCLUDE_DIRS
            "include"
            "interfaces/spi"
            "interfaces/uart"
            "interfaces/i2c"
            "interfaces/gpio"

        REQUIRES
            hw_device
    )

else()

    # Standalone host build
    add_library(hw_interface STATIC
        "interfaces/uart/hw_uart.c"
        "interfaces/i2c/hw_i2c.c"
        "interfaces/spi/hw_spi.c"
        "interfaces/gpio/hw_gpio.c"
    )

    target_include_directories(hw_interface
        PUBLIC
            "include"
            "interfaces/uart"
            "interfaces/i2c"
            "interfaces/gpio"
            "interfaces/spi"
    )

    target_link_libraries(hw_interface
        PUBLIC
            hw_device
        PRIVATE
            embedded_build_options
            embedded_sanitizers
    )

endif()
