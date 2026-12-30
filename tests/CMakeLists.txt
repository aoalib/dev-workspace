# ============================================================================
# Unit tests
# ============================================================================

# hw_device tests
add_executable(test_hw_device
    unit/test_hw_device.c
)

target_link_libraries(test_hw_device
    PRIVATE
        hw_device
        embedded_build_options
        embedded_sanitizers
)

add_test(
    NAME hw_device
    COMMAND test_hw_device
)


# hw_i2c tests
add_executable(test_hw_i2c
    unit/test_hw_i2c.c
)

target_link_libraries(test_hw_i2c
    PRIVATE
        hw_interface
        embedded_build_options
        embedded_sanitizers
)

add_test(
    NAME hw_i2c
    COMMAND test_hw_i2c
)


# hw_spi tests
add_executable(test_hw_spi
    unit/test_hw_spi.c
)

target_link_libraries(test_hw_spi
    PRIVATE
        hw_interface
        embedded_build_options
        embedded_sanitizers
)

add_test(
    NAME hw_spi
    COMMAND test_hw_spi
)


# hw_uart tests
add_executable(test_hw_uart
    unit/test_hw_uart.c
)

target_link_libraries(test_hw_uart
    PRIVATE
        hw_interface
        embedded_build_options
        embedded_sanitizers
)

add_test(
    NAME hw_uart
    COMMAND test_hw_uart
)
