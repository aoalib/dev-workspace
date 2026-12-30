#ifndef HW_GPIO_H
#define HW_GPIO_H

#include <stdint.h>

#include "hw_interface.h"
#include "hw_status.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
  HW_GPIO_MODE_INPUT = 0,
  HW_GPIO_MODE_OUTPUT,
} hw_gpio_mode_t;

typedef enum {
  HW_GPIO_PULL_NONE = 0,
  HW_GPIO_PULL_UP,
  HW_GPIO_PULL_DOWN,
} hw_gpio_pull_t;

typedef enum {
  HW_GPIO_LEVEL_LOW = 0,
  HW_GPIO_LEVEL_HIGH,
} hw_gpio_level_t;

typedef struct {
  hw_gpio_mode_t mode;
  hw_gpio_pull_t pull;
  hw_gpio_level_t initial_level;
} hw_gpio_config_t;

typedef struct {
  hw_status_t (*configure)(void *context, uint32_t pin,
                           const hw_gpio_config_t *config);

  hw_status_t (*set_level)(void *context, uint32_t pin, hw_gpio_level_t level);

  hw_status_t (*get_level)(void *context, uint32_t pin, hw_gpio_level_t *level);

} hw_gpio_ops_t;

hw_status_t hw_gpio_configure(hw_interface_handle_t interface, uint32_t pin,
                              const hw_gpio_config_t *config);

hw_status_t hw_gpio_set_level(hw_interface_handle_t interface, uint32_t pin,
                              hw_gpio_level_t level);

hw_status_t hw_gpio_get_level(hw_interface_handle_t interface, uint32_t pin,
                              hw_gpio_level_t *level);

#ifdef __cplusplus
}
#endif

#endif /* HW_GPIO_H */
