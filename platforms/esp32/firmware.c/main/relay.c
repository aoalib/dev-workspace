/**
 * @file relay.c
 * @brief ESP32 relay output implementation.
 */
#include <stdint.h>

#include "relay.h"

#include "app_config.h"

#include "driver/gpio.h"

static const gpio_num_t relay_pins[APP_RELAY_COUNT] = {
    APP_RELAY_1_GPIO, APP_RELAY_2_GPIO, APP_RELAY_3_GPIO, APP_RELAY_4_GPIO};

/**
 * @brief Convert a logical relay state to its physical GPIO level.
 *
 * @param enabled Logical relay state.
 *
 * @return Physical GPIO level.
 */
static uint32_t relay_get_gpio_level(bool enabled) {
#if APP_RELAY_ACTIVE_LOW
  return enabled ? 0U : 1U;
#else
  return enabled ? 1U : 0U;
#endif
}

/**
 * @brief Initialize all relay GPIOs as outputs and switch them OFF.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error code.
 */
esp_err_t relay_init(void) {
  for (size_t i = 0; i < APP_RELAY_COUNT; i++) {
    gpio_config_t config = {.pin_bit_mask = (1ULL << relay_pins[i]),
                            .mode = GPIO_MODE_OUTPUT,
                            .pull_up_en = GPIO_PULLUP_DISABLE,
                            .pull_down_en = GPIO_PULLDOWN_DISABLE,
                            .intr_type = GPIO_INTR_DISABLE};

    esp_err_t err = gpio_config(&config);
    if (err != ESP_OK) {
      return err;
    }

    err = gpio_set_level(relay_pins[i], relay_get_gpio_level(false));
    if (err != ESP_OK) {
      return err;
    }
  }

  return ESP_OK;
}

/**
 * @brief Set an individual relay output.
 *
 * @param index Zero-based relay index.
 * @param enabled Requested relay state.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error code.
 */
esp_err_t relay_set(size_t index, bool enabled) {
  if (index >= APP_RELAY_COUNT) {
    return ESP_ERR_INVALID_ARG;
  }

  return gpio_set_level(relay_pins[index], relay_get_gpio_level(enabled));
}

/**
 * @brief Set all relay outputs.
 *
 * @param states Array of requested relay states.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error code.
 */
esp_err_t relay_set_all(const bool states[]) {
  if (states == NULL) {
    return ESP_ERR_INVALID_ARG;
  }

  for (size_t i = 0; i < APP_RELAY_COUNT; i++) {
    esp_err_t err = relay_set(i, states[i]);
    if (err != ESP_OK) {
      return err;
    }
  }

  return ESP_OK;
}
