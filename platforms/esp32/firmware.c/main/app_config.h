/**
 * @file app_config.h
 * @brief Relay-panel application hardware configuration.
 */

#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "driver/gpio.h"
#include "driver/uart.h"

/** @brief Number of relay outputs managed by the application. */
#define APP_RELAY_COUNT 4U

/** @brief Relay output GPIO assignments. */
#define APP_RELAY_1_GPIO GPIO_NUM_16
#define APP_RELAY_2_GPIO GPIO_NUM_17
#define APP_RELAY_3_GPIO GPIO_NUM_18
#define APP_RELAY_4_GPIO GPIO_NUM_19

/** @brief Inverter RS485 UART GPIO assignments. */
#define APP_RS485_TX_GPIO GPIO_NUM_25
#define APP_RS485_RX_GPIO GPIO_NUM_26
#define APP_RS485_DE_RE_GPIO GPIO_NUM_27

/** @brief Inverter RS485 UART configuration. */
#define APP_RS485_UART_PORT UART_NUM_2
#define APP_RS485_BAUD_RATE 9600
/** @brief Relay output polarity. */


#define APP_RELAY_ACTIVE_LOW 1

#endif /* APP_CONFIG_H */
