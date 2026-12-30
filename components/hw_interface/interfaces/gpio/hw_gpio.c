#include <stddef.h>

#include "hw_gpio.h"

/* ----------------------------------------
 * Internal validation
 * ---------------------------------------- */

static hw_status_t validate_interface(hw_interface_handle_t interface) {
  if (interface == NULL) {
    return HW_NULLPTR;
  }

  if (interface->type != HW_INTERFACE_TYPE_GPIO) {
    return HW_INVALID_ARG;
  }

  if (interface->ops == NULL) {
    return HW_NULLPTR;
  }

  return HW_OK;
}

/* ----------------------------------------
 * GPIO configuration
 * ---------------------------------------- */

hw_status_t hw_gpio_configure(hw_interface_handle_t interface, uint32_t pin,
                              const hw_gpio_config_t *config) {
  if (config == NULL) {
    return HW_NULLPTR;
  }

  if (config->mode != HW_GPIO_MODE_INPUT &&
      config->mode != HW_GPIO_MODE_OUTPUT) {
    return HW_INVALID_ARG;
  }

  if (config->pull != HW_GPIO_PULL_NONE && config->pull != HW_GPIO_PULL_UP &&
      config->pull != HW_GPIO_PULL_DOWN) {
    return HW_INVALID_ARG;
  }

  if (config->initial_level != HW_GPIO_LEVEL_LOW &&
      config->initial_level != HW_GPIO_LEVEL_HIGH) {
    return HW_INVALID_ARG;
  }

  hw_status_t status = validate_interface(interface);

  if (status != HW_OK) {
    return status;
  }

  const hw_gpio_ops_t *ops = interface->ops;

  if (ops->configure == NULL) {
    return HW_NOT_SUPPORTED;
  }

  return ops->configure(interface->context, pin, config);
}

/* ----------------------------------------
 * GPIO output
 * ---------------------------------------- */

hw_status_t hw_gpio_set_level(hw_interface_handle_t interface, uint32_t pin,
                              hw_gpio_level_t level) {
  if (level != HW_GPIO_LEVEL_LOW && level != HW_GPIO_LEVEL_HIGH) {
    return HW_INVALID_ARG;
  }

  hw_status_t status = validate_interface(interface);

  if (status != HW_OK) {
    return status;
  }

  const hw_gpio_ops_t *ops = interface->ops;

  if (ops->set_level == NULL) {
    return HW_NOT_SUPPORTED;
  }

  return ops->set_level(interface->context, pin, level);
}

/* ----------------------------------------
 * GPIO input
 * ---------------------------------------- */

hw_status_t hw_gpio_get_level(hw_interface_handle_t interface, uint32_t pin,
                              hw_gpio_level_t *level) {
  if (level == NULL) {
    return HW_NULLPTR;
  }

  hw_status_t status = validate_interface(interface);

  if (status != HW_OK) {
    return status;
  }

  const hw_gpio_ops_t *ops = interface->ops;

  if (ops->get_level == NULL) {
    return HW_NOT_SUPPORTED;
  }

  return ops->get_level(interface->context, pin, level);
}
