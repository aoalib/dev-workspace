#ifndef ESP32_I2C_H
#define ESP32_I2C_H

#include <stdbool.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "driver/gpio.h"

#include "hw_device.h"
#include "hw_interface.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    i2c_port_num_t port;

    gpio_num_t sda_pin;
    gpio_num_t scl_pin;

    uint32_t clock_speed_hz;
    uint32_t timeout_ms;

    uint8_t glitch_ignore_cnt;
    bool enable_internal_pullup;
} esp32_i2c_config_t;

/**
 * @brief Register and initialize an ESP32 I2C master bus.
 *
 * @param config I2C bus configuration.
 * @param handle Receives the registered hardware device handle.
 *
 * @return HW_OK on success, otherwise an error status.
 */
hw_status_t esp32_i2c_register(
    const esp32_i2c_config_t *config,
    hw_handle_t *handle
);

/**
 * @brief Deinitialize and unregister an ESP32 I2C master bus.
 *
 * @param handle Registered hardware device handle.
 *
 * @return HW_OK on success, otherwise an error status.
 */
hw_status_t esp32_i2c_unregister(hw_handle_t handle);

/**
 * @brief Get the generic I2C interface for a registered bus.
 *
 * @param handle Registered hardware device handle.
 *
 * @return I2C interface, or NULL if the handle is invalid.
 */
hw_interface_handle_t esp32_i2c_get_interface(hw_handle_t handle);

#ifdef __cplusplus
}
#endif

#endif /* ESP32_I2C_H */
