#include <stddef.h>

#include "hw_spi.h"

static hw_status_t hw_spi_get_ops(hw_interface_handle_t interface,
                                  const hw_spi_ops_t **ops) {

  if (interface == NULL || ops == NULL) {
    return HW_NULLPTR;
  }
  if (interface->type != HW_INTERFACE_TYPE_SPI) {
    return HW_INVALID_ARG;
  }
  if (interface->ops == NULL) {
    return HW_NOT_INITIALIZED;
  }

  *ops = (const hw_spi_ops_t *)interface->ops;

  return HW_OK;
}

hw_status_t hw_spi_transfer(hw_interface_handle_t interface,
                            const hw_spi_config_t *config,
                            const hw_spi_transfer_t *transfer) {

  const hw_spi_ops_t *ops;
  hw_status_t status = hw_spi_get_ops(interface, &ops);

  if (status != HW_OK) {
    return status;
  }
  if (config == NULL || transfer == NULL) {
    return HW_NULLPTR;
  }

  if (config->clock_hz == 0U) {
    return HW_INVALID_ARG;
  }
  if (config->mode > HW_SPI_MODE_3) {
    return HW_INVALID_ARG;
  }
  if (config->bit_order > HW_SPI_LSB_FIRST) {
    return HW_INVALID_ARG;
  }
  if (transfer->size == 0U) {
    return HW_INVALID_ARG;
  }
  if (transfer->tx_data == NULL && transfer->rx_data == NULL) {
    return HW_INVALID_ARG;
  }

  if (ops->transfer == NULL) {
    return HW_NOT_SUPPORTED;
  }

  return ops->transfer(interface->context, config, transfer);
}
