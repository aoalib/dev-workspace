#pragma once

#include "driver/uart.h"
#include "hw_interface.h"
#include "hw_ops.h"

typedef struct {
  uart_port_t port;
  int tx_pin;
  int rx_pin;
  int baud;
  hw_interface_t interface; /* filled in by init */
} esp32_uart_t;

/* Lifecycle callbacks for hw_device. Context must be an esp32_uart_t. */
extern const hw_ops_t esp32_uart_device_ops;
