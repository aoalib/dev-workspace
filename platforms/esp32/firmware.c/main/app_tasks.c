/**
 * @file app_tasks.c
 * @brief Relay-panel FreeRTOS task implementations.
 */

#include "relay.h"

#include "esp_log.h"

#include "app_internal.h"

static const char *TAG = "app_tasks";

/**
 * @brief Manage relay outputs and process application messages.
 *
 * @param arg Unused task argument.
 */
void app_relay_task(void *arg)
{
    (void)arg;

    ESP_LOGI(TAG, "Initializing relay outputs");

    esp_err_t err = relay_init();

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Relay initialization failed: %s",
                 esp_err_to_name(err));
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "Relay outputs initialized");

    xEventGroupSetBits(app_event_group, APP_EVENT_RELAY_READY);

    for (;;) {
        app_message_t message;

        if (xQueueReceive(app_message_queue, &message, portMAX_DELAY) == pdPASS) {
            /* Relay command and telemetry processing will be added next. */
        }
    }
}

/**
 * @brief Poll inverter telemetry.
 *
 * @param arg Unused task argument.
 */
void app_inverter_task(void *arg) {
  (void)arg;

  ESP_LOGI(TAG, "Inverter task started");
  xEventGroupSetBits(app_event_group, APP_EVENT_INVERTER_READY);

  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

/**
 * @brief Handle control-panel communication.
 *
 * @param arg Unused task argument.
 */
void app_communication_task(void *arg) {
  (void)arg;

  ESP_LOGI(TAG, "Communication task started");
  xEventGroupSetBits(app_event_group, APP_EVENT_COMM_READY);

  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
