#ifndef ESP32_UART_H
#define ESP32_UART_H

#include <stdbool.h>

#include "driver/uart.h"

#include "hw_device.h"
#include "hw_uart.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uart_port_t port;
    uart_config_t uart_config;

    int tx_pin;
    int rx_pin;

    int rx_buffer_size;
    int tx_buffer_size;
} esp32_uart_config_t;

typedef struct {
    hw_handle_t device;
    hw_interface_t interface;

    esp32_uart_config_t config;

    bool installed;
} esp32_uart_t;

hw_status_t esp32_uart_register(
    const char *name,
    const esp32_uart_config_t *config,
    esp32_uart_t *uart
);

hw_status_t esp32_uart_unregister(esp32_uart_t *uart);

hw_interface_handle_t esp32_uart_get_interface(esp32_uart_t *uart);

#ifdef __cplusplus
}
#endif

#endif
