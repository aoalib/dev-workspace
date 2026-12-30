/**
 * @file modbus_rtu.c
 * @brief Modbus RTU frame validation and CRC implementation.
 */

#include <stddef.h>

#include "modbus_rtu.h"

uint16_t modbus_rtu_crc16(const uint8_t *data, uint16_t size) {
  if (data == NULL || size == 0) {
    return 0;
  }

  uint16_t crc = 0xFFFF;

  for (uint16_t i = 0; i < size; i++) {
    crc ^= data[i];

    for (uint8_t bit = 0; bit < 8; bit++) {
      if (crc & 0x0001) {
        crc >>= 1;
        crc ^= 0xA001;
      } else {
        crc >>= 1;
      }
    }
  }

  return crc;
}

hw_status_t modbus_rtu_build_frame(modbus_rtu_frame_t *frame,
                                   const uint8_t *data, uint16_t size) {
  if (frame == NULL || data == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0 || size > MODBUS_RTU_MAX_ADU_SIZE - 2) {
    return HW_INVALID_ARG;
  }

  memcpy(frame->data, data, size);

  uint16_t crc = modbus_rtu_crc16(data, size);

  frame->data[size] = (uint8_t)(crc & 0xFF);
  frame->data[size + 1] = (uint8_t)(crc >> 8);

  frame->size = size + 2;

  return HW_OK;
}

bool modbus_rtu_validate_frame(const modbus_rtu_frame_t *frame) {
  if (frame == NULL) {
    return false;
  }

  if (frame->size < 4 || frame->size > MODBUS_RTU_MAX_ADU_SIZE) {
    return false;
  }

  uint16_t calculated_crc = modbus_rtu_crc16(frame->data, frame->size - 2);

  uint16_t received_crc = (uint16_t)frame->data[frame->size - 2] |
                          ((uint16_t)frame->data[frame->size - 1] << 8);

  return calculated_crc == received_crc;
}
