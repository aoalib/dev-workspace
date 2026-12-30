/**
 * @file app_internal.h
 * @brief Internal relay-panel application definitions.
 */

#ifndef APP_INTERNAL_H
#define APP_INTERNAL_H

#include "app.h"

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

/** @brief Application message types. */
typedef enum {
    APP_MESSAGE_CONTROL,
    APP_MESSAGE_TELEMETRY
} app_message_type_t;

/**
 * @brief Message passed to the relay-control task.
 */
typedef struct {
    app_message_type_t type;

    union {
        app_control_command_t control;
        app_inverter_telemetry_t telemetry;
    } data;
} app_message_t;

/** @brief Application event group bits. */
#define APP_EVENT_RELAY_READY       (1U << 0)
#define APP_EVENT_INVERTER_READY    (1U << 1)
#define APP_EVENT_COMM_READY        (1U << 2)

/** @brief Application message queue capacity. */
#define APP_MESSAGE_QUEUE_LENGTH 8U

/** @brief Queue shared between application tasks. */
extern QueueHandle_t app_message_queue;

/** @brief Application readiness event group. */
extern EventGroupHandle_t app_event_group;

/**
 * @brief Relay-control task.
 *
 * @param arg Task argument.
 */
void app_relay_task(void *arg);

/**
 * @brief Inverter polling task.
 *
 * @param arg Task argument.
 */
void app_inverter_task(void *arg);

/**
 * @brief Control-panel communication task.
 *
 * @param arg Task argument.
 */
void app_communication_task(void *arg);

#endif /* APP_INTERNAL_H */
