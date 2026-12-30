#ifndef HW_SPI_H
#define HW_SPI_H 1

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#include <stdint.h>

#include "hw_interface.h"
#include "hw_status.h"

typedef enum {
  HW_SPI_MODE_0 = 0,
  HW_SPI_MODE_1,
  HW_SPI_MODE_2,
  HW_SPI_MODE_3
} hw_spi_mode_t;

typedef enum { HW_SPI_MSB_FIRST = 0, HW_SPI_LSB_FIRST } hw_spi_bit_order_t;

typedef struct {
  uint32_t clock_hz;
  hw_spi_mode_t mode;
  hw_spi_bit_order_t bit_order;
  uint32_t chip_select;
} hw_spi_config_t;

typedef struct {
  const uint8_t *tx_data;
  uint8_t *rx_data;
  uint16_t size;
} hw_spi_transfer_t;

typedef struct {
  hw_status_t (*transfer)(void *context, const hw_spi_config_t *config,
                          const hw_spi_transfer_t *transfer);
} hw_spi_ops_t;

hw_status_t hw_spi_transfer(hw_interface_handle_t interface,
                            const hw_spi_config_t *config,
                            const hw_spi_transfer_t *transfer);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !HW_SPI_H
