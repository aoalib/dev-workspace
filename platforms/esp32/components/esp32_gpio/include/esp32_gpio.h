#ifndef ESP32_GPIO_H
#define ESP32_GPIO_H

#include "hw_device.h"
#include "hw_interface.h"
#include "hw_status.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Register an ESP32 GPIO controller.
 *
 * The device is registered but not initialized.
 *
 * @param name  Device name.
 * @param handle Output device handle.
 *
 * @return HW_OK on success, otherwise an error code.
 */
hw_status_t esp32_gpio_register(
    const char *name,
    hw_handle_t *handle
);

/**
 * @brief Unregister an ESP32 GPIO controller.
 *
 * Deinitializes the controller if it is initialized.
 *
 * @param handle Device handle.
 *
 * @return HW_OK on success, otherwise an error code.
 */
hw_status_t esp32_gpio_unregister(hw_handle_t handle);

/**
 * @brief Retrieve the generic GPIO interface.
 *
 * The device must be initialized before calling this function.
 *
 * @param handle Device handle.
 *
 * @return GPIO interface handle, or NULL on failure.
 */
hw_interface_handle_t esp32_gpio_get_interface(hw_handle_t handle);

#ifdef __cplusplus
}
#endif

#endif /* ESP32_GPIO_H */
