#ifndef HW_I2C_H
#define HW_I2C_H 1

#include <stdint.h>

#include "hw_interface.h"
#include "hw_status.h"

typedef struct {
  hw_status_t (*write)(void *context, uint8_t address, const uint8_t *data,
                       uint16_t size);
  hw_status_t (*read)(void *context, uint8_t address, uint8_t *data,
                      uint16_t size);
  hw_status_t (*write_read)(void *context, uint8_t address,
                            const uint8_t *write_data, uint16_t write_size,
                            uint8_t *read_data, uint16_t read_size);
} hw_i2c_ops_t;

hw_status_t hw_i2c_write(hw_interface_handle_t interface, uint8_t address,
                         const uint8_t *data, uint16_t size);
hw_status_t hw_i2c_read(hw_interface_handle_t interface, uint8_t address,
                        uint8_t *data, uint16_t size);
hw_status_t hw_i2c_write_read(hw_interface_handle_t interface, uint8_t address,
                              const uint8_t *write_data, uint16_t write_size,
                              uint8_t *read_data, uint16_t read_size);

#endif // !HW_I2C_H
