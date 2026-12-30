/**
 * @file main.c
 * @brief ESP32 relay-panel application entry point.
 */

#include "esp_log.h"

#include "app.h"

static const char *TAG = "main";

/**
 * @brief ESP-IDF application entry point.
 *
 * @return None.
 */
void app_main(void) {
  ESP_LOGI(TAG, "Starting relay-panel firmware");

  esp_err_t err = app_init();

  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Application initialization failed: %s",
             esp_err_to_name(err));
    return;
  }

  ESP_LOGI(TAG, "Relay-panel application initialized");
}
