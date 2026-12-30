/**
 * @file app.h
 * @brief Relay-panel application types and declarations.
 */

#ifndef APP_H
#define APP_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

#include "app_config.h"

/**
 * @brief Relay-panel operating modes.
 */
typedef enum {
    APP_MODE_AUTOMATIC, /**< Relay panel controls relays using inverter data. */
    APP_MODE_MANUAL,    /**< Control panel dictates relay states. */
    APP_MODE_DISABLED  /**< All relays are forced OFF. */
} app_mode_t;

/**
 * @brief Represents the requested state of all relay outputs.
 */
typedef struct {
    bool states[APP_RELAY_COUNT]; /**< false = OFF, true = ON. */
} app_relay_state_t;

/**
 * @brief Represents a control command received from the control panel.
 */
typedef struct {
    app_mode_t mode;                 /**< Requested operating mode. */
    app_relay_state_t relay_state;   /**< Requested relay states for Manual mode. */
} app_control_command_t;

/**
 * @brief Inverter telemetry snapshot.
 */
typedef struct {
    float battery_voltage; /**< Battery voltage in volts. */
    float battery_soc;     /**< Battery state of charge in percent. */
    float ac_input_voltage;  /**< AC input voltage in volts. */
    float ac_output_voltage; /**< AC output voltage in volts. */

    bool valid; /**< Indicates whether the telemetry snapshot is valid. */
} app_inverter_telemetry_t;

/**
 * @brief Initialize and start the relay-panel application.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error code.
 */
esp_err_t app_init(void);

#endif /* APP_H */
