/**
 * @file relay.h
 * @brief Relay output interface.
 */

#ifndef RELAY_H
#define RELAY_H

#include <stdbool.h>
#include <stddef.h>

#include "esp_err.h"

/**
 * @brief Initialize all relay outputs in the OFF state.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error code.
 */
esp_err_t relay_init(void);

/**
 * @brief Set the state of an individual relay.
 *
 * @param index Zero-based relay index.
 * @param enabled true to turn ON, false to turn OFF.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error code.
 */
esp_err_t relay_set(size_t index, bool enabled);

/**
 * @brief Set the state of all relay outputs.
 *
 * @param states Array containing the requested relay states.
 *
 * @return ESP_OK on success, otherwise an ESP-IDF error code.
 */
esp_err_t relay_set_all(const bool states[]);

#endif /* RELAY_H */
