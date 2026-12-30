#include "esp32_uart.h"
#include "hw_device.h"
#include "hw_uart.h"

#define RX_BUFFER_SIZE 256 /* must exceed the 128-byte hardware FIFO */

static hw_status_t uart_write_op(void *context, const uint8_t *data,
                                 uint16_t size) {
  const esp32_uart_t *uart = context;
  const int sent = uart_write_bytes(uart->port, data, size);
  return (sent == (int)size) ? HW_OK : HW_IOERR;
}

static hw_status_t uart_read_op(void *context, uint8_t *data, uint16_t size,
                                uint16_t *received) {
  const esp32_uart_t *uart = context;
  const int count = uart_read_bytes(uart->port, data, size, 0); /* no wait */
  if (count < 0) {
    return HW_IOERR;
  }
  *received = (uint16_t)count;
  return HW_OK;
}

static const hw_uart_ops_t uart_ops = {.write = uart_write_op,
                                       .read = uart_read_op};

static hw_status_t uart_init(hw_handle_t handle) {
  esp32_uart_t *uart = hw_device_get_context(handle);
  if (uart == NULL) {
    return HW_NULLPTR;
  }

  const uart_config_t config = {
      .baud_rate = uart->baud,
      .data_bits = UART_DATA_8_BITS,
      .parity = UART_PARITY_DISABLE,
      .stop_bits = UART_STOP_BITS_1,
      .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
      .source_clk = UART_SCLK_DEFAULT,
  };

  /* TX buffer 0: write blocks until the bytes are in the FIFO. */
  if (uart_driver_install(uart->port, RX_BUFFER_SIZE, 0, 0, NULL, 0) !=
      ESP_OK) {
    return HW_ERROR;
  }

  if (uart_param_config(uart->port, &config) != ESP_OK ||
      uart_set_pin(uart->port, uart->tx_pin, uart->rx_pin, UART_PIN_NO_CHANGE,
                   UART_PIN_NO_CHANGE) != ESP_OK) {
    (void)uart_driver_delete(uart->port); /* don't leak the driver */
    return HW_ERROR;
  }

  uart->interface = (hw_interface_t){
      .type = HW_INTERFACE_TYPE_UART, .ops = &uart_ops, .context = uart};
  return HW_OK;
}

static hw_status_t uart_deinit(hw_handle_t handle) {
  esp32_uart_t *uart = hw_device_get_context(handle);
  if (uart == NULL) {
    return HW_NULLPTR;
  }
  if (uart_driver_delete(uart->port) != ESP_OK) {
    return HW_ERROR;
  }
  uart->interface.ops = NULL; /* later I/O gets HW_NOT_INITIALIZED */
  return HW_OK;
}

const hw_ops_t esp32_uart_device_ops = {.init = uart_init,
                                        .deinit = uart_deinit};
