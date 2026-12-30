/**
 * @file app.c
 * @brief Relay-panel application initialization.
 */

#include "app_internal.h"

#include "esp_log.h"

static const char *TAG = "relay_panel";

QueueHandle_t app_message_queue;
EventGroupHandle_t app_event_group;

/**
 * @brief Initialize the relay-panel application and start its tasks.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error code.
 */
esp_err_t app_init(void)
{
    app_message_queue = xQueueCreate(
        APP_MESSAGE_QUEUE_LENGTH
        sizeof(app_message_t));

    if (app_message_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create application message queue");
        return ESP_ERR_NO_MEM;
    }

    app_event_group = xEventGroupCreate();

    if (app_event_group == NULL) {
        ESP_LOGE(TAG, "Failed to create application event group");
        vQueueDelete(app_message_queue);
        app_message_queue = NULL;
        return ESP_ERR_NO_MEM;
    }

    if (xTaskCreate(app_relay_task, "relay_task", 3072, NULL, 5, NULL) != pdPASS ||
        xTaskCreate(app_inverter_task, "inverter_task", 3072, NULL, 4, NULL) != pdPASS ||
        xTaskCreate(app_communication_task, "communication_task", 3072, NULL, 3, NULL) != pdPASS) {
        ESP_LOGE(TAG, "Failed to create application tasks");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Application tasks started");

    return ESP_OK;
}
