/**
 * @file modbus_rtu.h
 * @brief Generic Modbus RTU protocol definitions.
 */

#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H 1

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "hw_status.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MODBUS_RTU_MAX_PDU_SIZE 253
#define MODBUS_RTU_MAX_ADU_SIZE 256

/**
 * Modbus function codes.
 */
typedef enum {
  MODBUS_FC_READ_COILS = 0x01,
  MODBUS_FC_READ_DISCRETE_INPUTS = 0x02,
  MODBUS_FC_READ_HOLDING_REGISTERS = 0x03,
  MODBUS_FC_READ_INPUT_REGISTERS = 0x04,
  MODBUS_FC_WRITE_SINGLE_COIL = 0x05,
  MODBUS_FC_WRITE_SINGLE_REGISTER = 0x06,
  MODBUS_FC_WRITE_MULTIPLE_COILS = 0x0F,
  MODBUS_FC_WRITE_MULTIPLE_REGISTERS = 0x10,
} modbus_function_code_t;

/**
 * @brief Modbus exception response codes.
 *
 * These values are returned by a Modbus slave when it cannot
 * process a request. MODBUS_EXCEPTION_NONE indicates that no
 * exception has been recorded.
 */
typedef enum {
  MODBUS_EXCEPTION_NONE = 0x00,
  MODBUS_EXCEPTION_ILLEGAL_FUNCTION = 0x01,
  MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS = 0x02,
  MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE = 0x03,
  MODBUS_EXCEPTION_SLAVE_DEVICE_FAILURE = 0x04,
  MODBUS_EXCEPTION_ACKNOWLEDGE = 0x05,
  MODBUS_EXCEPTION_SLAVE_DEVICE_BUSY = 0x06,
  MODBUS_EXCEPTION_MEMORY_PARITY_ERROR = 0x08,
  MODBUS_EXCEPTION_GATEWAY_PATH_UNAVAILABLE = 0x0A,
  MODBUS_EXCEPTION_GATEWAY_TARGET_FAILED = 0x0B,
} modbus_exception_t;

/**
 * Modbus RTU frame.
 */
typedef struct {
  uint8_t data[MODBUS_RTU_MAX_ADU_SIZE];
  uint16_t size;
} modbus_rtu_frame_t;

/**
 * Calculate Modbus CRC-16.
 *
 * @param data Data buffer.
 * @param size Number of bytes.
 *
 * @return Calculated CRC-16 value.
 */
uint16_t modbus_rtu_crc16(const uint8_t *data, uint16_t size);

/**
 * Build a Modbus RTU frame.
 *
 * @param frame Destination frame.
 * @param data Frame data without CRC.
 * @param size Number of data bytes.
 *
 * @return HW_OK on success, otherwise an error.
 */
hw_status_t modbus_rtu_build_frame(modbus_rtu_frame_t *frame,
                                   const uint8_t *data, uint16_t size);

/**
 * Validate a complete Modbus RTU frame, including its CRC.
 *
 * @param frame Frame to validate.
 *
 * @return true if valid, otherwise false.
 */
bool modbus_rtu_validate_frame(const modbus_rtu_frame_t *frame);

#ifdef __cplusplus
}
#endif

#endif // MODBUS_RTU_H
