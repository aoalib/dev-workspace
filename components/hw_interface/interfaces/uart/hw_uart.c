#include <stddef.h>

#include "hw_uart.h"

static hw_status_t hw_uart_get_ops(hw_interface_handle_t interface,
                                   const hw_uart_ops_t **ops) {
  if (interface == NULL) {
    return HW_NULLPTR;
  }

  if (interface->type != HW_INTERFACE_TYPE_UART) {
    return HW_INVALID_ARG;
  }

  if (interface->ops == NULL) {
    return HW_NOT_INITIALIZED;
  }

  *ops = interface->ops;

  return HW_OK;
}

hw_status_t hw_uart_write(hw_interface_handle_t interface, const uint8_t *data,
                          uint16_t size) {
  const hw_uart_ops_t *ops;
  hw_status_t status;

  if (data == NULL) {
    return HW_NULLPTR;
  }
  if (size == 0U) {
    return HW_INVALID_ARG;
  }

  status = hw_uart_get_ops(interface, &ops);
  if (status != HW_OK) {
    return status;
  }
  if (ops->write == NULL) {
    return HW_NOT_SUPPORTED;
  }
  return ops->write(interface->context, data, size);
}

hw_status_t hw_uart_read(hw_interface_handle_t interface, uint8_t *data,
                         uint16_t size, uint16_t *received) {
  const hw_uart_ops_t *ops;
  hw_status_t status;

  if (data == NULL || received == NULL) {
    return HW_NULLPTR;
  }
  *received = 0U;
  if (size == 0U) {
    return HW_INVALID_ARG;
  }

  status = hw_uart_get_ops(interface, &ops);
  if (status != HW_OK) {
    return status;
  }
  if (ops->read == NULL) {
    return HW_NOT_SUPPORTED;
  }
  return ops->read(interface->context, data, size, received);
}
