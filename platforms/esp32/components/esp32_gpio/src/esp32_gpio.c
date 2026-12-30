#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "esp_err.h"
#include "esp_log.h"

#include "driver/gpio.h"
#include "soc/soc_caps.h"

#include "hw_device.h"
#include "hw_gpio.h"
#include "hw_interface.h"
#include "hw_status.h"

#include "esp32_gpio.h"

static const char *TAG = "esp32_gpio";

/* ----------------------------------------
 * Private context
 * ---------------------------------------- */

typedef struct {
  hw_handle_t device;

  hw_interface_t interface;

  uint64_t configured_pins;
  uint64_t output_pins;

  bool initialized;
} esp32_gpio_t;

/* ----------------------------------------
 * ESP-IDF error mapping
 * ---------------------------------------- */

static hw_status_t map_esp_err(esp_err_t err) {
  switch (err) {
  case ESP_OK:
    return HW_OK;

  case ESP_ERR_INVALID_ARG:
    return HW_INVALID_ARG;

  case ESP_ERR_NO_MEM:
    return HW_NO_MEMORY;

  case ESP_ERR_INVALID_STATE:
    return HW_INVALID_STATE;

  case ESP_ERR_TIMEOUT:
    return HW_TIMEOUT;

  default:
    return HW_IOERR;
  }
}

/* ----------------------------------------
 * Pin validation
 * ---------------------------------------- */

static hw_status_t validate_pin(uint32_t pin, bool output) {
  if (pin >= SOC_GPIO_PIN_COUNT || pin >= 64) {
    return HW_INVALID_ARG;
  }

  if (!GPIO_IS_VALID_GPIO((gpio_num_t)pin)) {
    return HW_INVALID_ARG;
  }

  if (output && !GPIO_IS_VALID_OUTPUT_GPIO((gpio_num_t)pin)) {
    return HW_INVALID_ARG;
  }

  return HW_OK;
}

/* ----------------------------------------
 * Device initialization
 * ---------------------------------------- */

static hw_status_t esp32_gpio_init(hw_handle_t handle) {
  esp32_gpio_t *ctx = hw_device_get_context(handle);

  if (ctx == NULL) {
    return HW_NULLPTR;
  }

  ctx->configured_pins = 0;
  ctx->output_pins = 0;
  ctx->initialized = true;

  ESP_LOGI(TAG, "GPIO controller initialized");

  return HW_OK;
}

/* ----------------------------------------
 * Device deinitialization
 * ---------------------------------------- */

static hw_status_t esp32_gpio_deinit(hw_handle_t handle) {
  esp32_gpio_t *ctx = hw_device_get_context(handle);

  if (ctx == NULL) {
    return HW_NULLPTR;
  }

  if (!ctx->initialized) {
    return HW_INVALID_STATE;
  }

  for (uint32_t pin = 0; pin < SOC_GPIO_PIN_COUNT && pin < 64; pin++) {
    uint64_t mask = UINT64_C(1) << pin;

    if ((ctx->configured_pins & mask) == 0) {
      continue;
    }

    esp_err_t err = gpio_reset_pin((gpio_num_t)pin);

    if (err != ESP_OK) {
      ESP_LOGE(TAG, "Failed to reset GPIO%" PRIu32 ": %s", pin,
               esp_err_to_name(err));
      return map_esp_err(err);
    }
  }

  ctx->configured_pins = 0;
  ctx->output_pins = 0;
  ctx->initialized = false;

  ESP_LOGI(TAG, "GPIO controller deinitialized");

  return HW_OK;
}

/* ----------------------------------------
 * GPIO configuration
 * ---------------------------------------- */

static hw_status_t esp32_gpio_configure_pin(void *context, uint32_t pin,
                                            const hw_gpio_config_t *config) {
  esp32_gpio_t *ctx = context;

  if (ctx == NULL || config == NULL) {
    return HW_NULLPTR;
  }

  if (!ctx->initialized) {
    return HW_NOT_INITIALIZED;
  }

  hw_status_t status = validate_pin(pin, config->mode == HW_GPIO_MODE_OUTPUT);

  if (status != HW_OK) {
    return status;
  }

  gpio_config_t cfg = {
      .pin_bit_mask = UINT64_C(1) << pin,
      .mode = config->mode == HW_GPIO_MODE_OUTPUT ? GPIO_MODE_OUTPUT
                                                  : GPIO_MODE_INPUT,
      .pull_up_en = config->pull == HW_GPIO_PULL_UP ? GPIO_PULLUP_ENABLE
                                                    : GPIO_PULLUP_DISABLE,
      .pull_down_en = config->pull == HW_GPIO_PULL_DOWN ? GPIO_PULLDOWN_ENABLE
                                                        : GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };

  esp_err_t err = gpio_config(&cfg);

  if (err != ESP_OK) {
    return map_esp_err(err);
  }

  uint64_t mask = UINT64_C(1) << pin;

  if (config->mode == HW_GPIO_MODE_OUTPUT) {
    err = gpio_set_level((gpio_num_t)pin,
                         config->initial_level == HW_GPIO_LEVEL_HIGH);

    if (err != ESP_OK) {
      gpio_reset_pin((gpio_num_t)pin);
      return map_esp_err(err);
    }

    ctx->output_pins |= mask;
  } else {
    ctx->output_pins &= ~mask;
  }

  ctx->configured_pins |= mask;

  return HW_OK;
}

/* ----------------------------------------
 * GPIO output
 * ---------------------------------------- */

static hw_status_t esp32_gpio_set_level(void *context, uint32_t pin,
                                        hw_gpio_level_t level) {
  esp32_gpio_t *ctx = context;

  if (ctx == NULL) {
    return HW_NULLPTR;
  }

  if (!ctx->initialized) {
    return HW_NOT_INITIALIZED;
  }

  hw_status_t status = validate_pin(pin, true);

  if (status != HW_OK) {
    return status;
  }

  uint64_t mask = UINT64_C(1) << pin;

  if ((ctx->configured_pins & mask) == 0 || (ctx->output_pins & mask) == 0) {
    return HW_INVALID_STATE;
  }

  esp_err_t err = gpio_set_level((gpio_num_t)pin, level == HW_GPIO_LEVEL_HIGH);

  return map_esp_err(err);
}

/* ----------------------------------------
 * GPIO input
 * ---------------------------------------- */

static hw_status_t esp32_gpio_get_level(void *context, uint32_t pin,
                                        hw_gpio_level_t *level) {
  esp32_gpio_t *ctx = context;

  if (ctx == NULL || level == NULL) {
    return HW_NULLPTR;
  }

  if (!ctx->initialized) {
    return HW_NOT_INITIALIZED;
  }

  hw_status_t status = validate_pin(pin, false);

  if (status != HW_OK) {
    return status;
  }

  uint64_t mask = UINT64_C(1) << pin;

  if ((ctx->configured_pins & mask) == 0) {
    return HW_INVALID_STATE;
  }

  *level =
      gpio_get_level((gpio_num_t)pin) ? HW_GPIO_LEVEL_HIGH : HW_GPIO_LEVEL_LOW;

  return HW_OK;
}

/* ----------------------------------------
 * Generic GPIO operations
 * ---------------------------------------- */

static const hw_gpio_ops_t gpio_ops = {
    .configure = esp32_gpio_configure_pin,
    .set_level = esp32_gpio_set_level,
    .get_level = esp32_gpio_get_level,
};

/* ----------------------------------------
 * Generic device operations
 * ---------------------------------------- */

static const hw_ops_t device_ops = {
    .init = esp32_gpio_init,
    .deinit = esp32_gpio_deinit,
};

/* ----------------------------------------
 * Device registration
 * ---------------------------------------- */

hw_status_t esp32_gpio_register(const char *name, hw_handle_t *handle) {
  if (name == NULL || handle == NULL) {
    return HW_NULLPTR;
  }

  esp32_gpio_t *ctx = calloc(1, sizeof(*ctx));

  if (ctx == NULL) {
    return HW_NO_MEMORY;
  }

  ctx->interface = (hw_interface_t){
      .type = HW_INTERFACE_TYPE_GPIO,
      .ops = &gpio_ops,
      .context = ctx,
  };

  hw_device_config_t config = {
      .name = name,
      .ops = &device_ops,
      .context = ctx,
  };

  hw_status_t status = hw_device_register(&config, handle);

  if (status != HW_OK) {
    free(ctx);
    return status;
  }

  ctx->device = *handle;

  ESP_LOGI(TAG, "GPIO device registered: %s", name);

  return HW_OK;
}

/* ----------------------------------------
 * Device unregistration
 * ---------------------------------------- */

hw_status_t esp32_gpio_unregister(hw_handle_t handle) {
  esp32_gpio_t *ctx = hw_device_get_context(handle);

  if (ctx == NULL) {
    return HW_INVALID_ARG;
  }

  hw_status_t status =
      hw_device_get_state(handle) == HW_DEVICE_STATE_INITIALIZED
          ? hw_device_deinit(handle)
          : HW_OK;

  if (status != HW_OK) {
    return status;
  }

  status = hw_device_unregister(handle);

  if (status != HW_OK) {
    return status;
  }

  ESP_LOGI(TAG, "GPIO device unregistered");

  free(ctx);

  return HW_OK;
}

/* ----------------------------------------
 * Interface retrieval
 * ---------------------------------------- */

hw_interface_handle_t esp32_gpio_get_interface(hw_handle_t handle) {
  esp32_gpio_t *ctx = hw_device_get_context(handle);

  if (ctx == NULL) {
    return NULL;
  }

  if (hw_device_get_state(handle) != HW_DEVICE_STATE_INITIALIZED) {
    return NULL;
  }

  return &ctx->interface;
}
