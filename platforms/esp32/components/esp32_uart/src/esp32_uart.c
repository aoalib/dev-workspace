#include <stddef.h>
#include <string.h>

#include "esp32_uart.h"

/* Device lifecycle callbacks. */
static hw_status_t esp32_uart_init(hw_handle_t handle);
static hw_status_t esp32_uart_deinit(hw_handle_t handle);

/* UART interface callbacks. */
static hw_status_t esp32_uart_write(void *context, const uint8_t *data,
                                    uint16_t size);

static hw_status_t esp32_uart_read(void *context, uint8_t *data, uint16_t size,
                                   uint16_t *received);

/*
 * Device lifecycle operations.
 */
static const hw_ops_t device_ops = {
    .init = esp32_uart_init,
    .deinit = esp32_uart_deinit,
};

/*
 * Generic UART operations.
 */
static const hw_uart_ops_t uart_ops = {
    .write = esp32_uart_write,
    .read = esp32_uart_read,
};

/* --------------------------------------------------------- */
/* Device lifecycle                                          */
/* --------------------------------------------------------- */

static hw_status_t esp32_uart_init(hw_handle_t handle) {
  esp32_uart_t *uart = hw_device_get_context(handle);

  if (uart == NULL) {
    return HW_INVALID_ARG;
  }

  if (uart->installed) {
    return HW_ALREADY_INITIALIZED;
  }

  esp_err_t err =
      uart_driver_install(uart->config.port, uart->config.rx_buffer_size,
                          uart->config.tx_buffer_size, 0, NULL, 0);

  if (err != ESP_OK) {
    return err == ESP_ERR_NO_MEM ? HW_NO_MEMORY : HW_IOERR;
  }

  uart->installed = true;

  err = uart_param_config(uart->config.port, &uart->config.uart_config);

  if (err != ESP_OK) {
    goto rollback;
  }

  err =
      uart_set_pin(uart->config.port, uart->config.tx_pin, uart->config.rx_pin,
                   UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

  if (err != ESP_OK) {
    goto rollback;
  }

  return HW_OK;

rollback:
  (void)uart_driver_delete(uart->config.port);
  uart->installed = false;

  return HW_IOERR;
}

static hw_status_t esp32_uart_deinit(hw_handle_t handle) {
  esp32_uart_t *uart = hw_device_get_context(handle);

  if (uart == NULL) {
    return HW_INVALID_ARG;
  }

  if (!uart->installed) {
    return HW_NOT_INITIALIZED;
  }

  esp_err_t err = uart_driver_delete(uart->config.port);

  if (err != ESP_OK) {
    return HW_IOERR;
  }

  uart->installed = false;

  return HW_OK;
}

/* --------------------------------------------------------- */
/* UART interface                                            */
/* --------------------------------------------------------- */

static hw_status_t esp32_uart_write(void *context, const uint8_t *data,
                                    uint16_t size) {
  esp32_uart_t *uart = context;

  if (uart == NULL || data == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0U) {
    return HW_INVALID_ARG;
  }

  if (!uart->installed) {
    return HW_NOT_INITIALIZED;
  }

  int written = uart_write_bytes(uart->config.port, data, size);

  if (written < 0 || written != (int)size) {
    return HW_IOERR;
  }

  esp_err_t err = uart_wait_tx_done(uart->config.port, pdMS_TO_TICKS(1000));

  if (err == ESP_ERR_TIMEOUT) {
    return HW_TIMEOUT;
  }

  if (err != ESP_OK) {
    return HW_IOERR;
  }

  return HW_OK;
}

static hw_status_t esp32_uart_read(void *context, uint8_t *data, uint16_t size,
                                   uint16_t *received) {
  esp32_uart_t *uart = context;

  if (uart == NULL || data == NULL || received == NULL) {
    return HW_NULLPTR;
  }

  *received = 0U;

  if (size == 0U) {
    return HW_INVALID_ARG;
  }

  if (!uart->installed) {
    return HW_NOT_INITIALIZED;
  }

  int count = uart_read_bytes(uart->config.port, data, size, 0);

  if (count < 0) {
    return HW_IOERR;
  }

  *received = (uint16_t)count;

  return HW_OK;
}

/* --------------------------------------------------------- */
/* Registration                                              */
/* --------------------------------------------------------- */

hw_status_t esp32_uart_register(const char *name,
                                const esp32_uart_config_t *config,
                                esp32_uart_t *uart) {
  if (name == NULL || config == NULL || uart == NULL) {
    return HW_NULLPTR;
  }

  if (config->rx_buffer_size < 0 || config->tx_buffer_size < 0) {
    return HW_INVALID_ARG;
  }

  memset(uart, 0, sizeof(*uart));

  uart->config = *config;

  uart->interface.type = HW_INTERFACE_TYPE_UART;
  uart->interface.ops = &uart_ops;
  uart->interface.context = uart;

  const hw_device_config_t device_config = {
      .name = name,
      .ops = &device_ops,
      .context = uart,
  };

  return hw_device_register(&device_config, &uart->device);
}

hw_status_t esp32_uart_unregister(esp32_uart_t *uart) {
  if (uart == NULL) {
    return HW_NULLPTR;
  }

  if (hw_device_get_state(uart->device) == HW_DEVICE_STATE_INITIALIZED) {

    hw_status_t status = hw_device_deinit(uart->device);

    if (status != HW_OK) {
      return status;
    }
  }

  return hw_device_unregister(uart->device);
}

hw_interface_handle_t esp32_uart_get_interface(esp32_uart_t *uart) {
  if (uart == NULL) {
    return NULL;
  }

  return &uart->interface;
}
