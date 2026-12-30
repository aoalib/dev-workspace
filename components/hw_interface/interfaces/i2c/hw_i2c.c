#include <stddef.h>

#include "hw_i2c.h"

static hw_status_t hw_i2c_get_ops(hw_interface_handle_t interface,
                                  const hw_i2c_ops_t **ops) {
  if (interface == NULL || ops == NULL) {
    return HW_NULLPTR;
  }

  if (interface->type != HW_INTERFACE_TYPE_I2C) {
    return HW_INVALID_ARG;
  }

  if (interface->ops == NULL) {
    return HW_NOT_INITIALIZED;
  }

  *ops = interface->ops;

  return HW_OK;
}

hw_status_t hw_i2c_write(hw_interface_handle_t interface, uint8_t address,
                         const uint8_t *data, uint16_t size) {
  const hw_i2c_ops_t *ops;
  hw_status_t status;

  if (data == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0U || address > 0x7FU) {
    return HW_INVALID_ARG;
  }
  status = hw_i2c_get_ops(interface, &ops);

  if (status != HW_OK) {
    return status;
  }
  if (ops->write == NULL) {
    return HW_NOT_SUPPORTED;
  }
  return ops->write(interface->context, address, data, size);
}

hw_status_t hw_i2c_read(hw_interface_handle_t interface, uint8_t address,
                        uint8_t *data, uint16_t size) {
  const hw_i2c_ops_t *ops;
  hw_status_t status;

  if (data == NULL) {
    return HW_NULLPTR;
  }
  if (size == 0U || address > 0x7FU) {
    return HW_INVALID_ARG;
  }
  status = hw_i2c_get_ops(interface, &ops);

  if (status != HW_OK) {
    return status;
  }
  if (ops->read == NULL) {
    return HW_NOT_SUPPORTED;
  }
  return ops->read(interface->context, address, data, size);
}

hw_status_t hw_i2c_write_read(hw_interface_handle_t interface, uint8_t address,
                              const uint8_t *write_data, uint16_t write_size,
                              uint8_t *read_data, uint16_t read_size) {

  const hw_i2c_ops_t *ops;
  hw_status_t status;

  if (write_data == NULL || read_data == NULL) {
    return HW_NULLPTR;
  }
  if (write_size == 0U || read_size == 0U || address > 0x7FU) {
    return HW_INVALID_ARG;
  }

  status = hw_i2c_get_ops(interface, &ops);

  if (status != HW_OK) {
    return status;
  }
  if (ops->write_read == NULL) {
    return HW_NOT_SUPPORTED;
  }
  return ops->write_read(interface->context, address, write_data, write_size,
                         read_data, read_size);
}
