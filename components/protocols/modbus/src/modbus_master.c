#include <stddef.h>
#include <string.h>

#include "modbus_master.h"

static hw_status_t modbus_master_transmit(modbus_master_t *master,
                                          const modbus_rtu_frame_t *frame);

static hw_status_t modbus_master_receive(modbus_master_t *master,
                                         modbus_rtu_frame_t *frame,
                                         uint16_t expected_size);

static hw_status_t modbus_master_validate_response(
    modbus_master_t *master, const modbus_rtu_frame_t *frame,
    uint8_t function_code, uint8_t expected_byte_count);

/**
 * Internal helpers
 */

/**
 * @brief Transmit a Modbus RTU frame through the RS485 transport.
 *
 * Clears the previous exception state before transmitting the frame.
 *
 * @param[in,out] master Initialized Modbus master instance.
 * @param[in] frame Modbus RTU frame to transmit.
 *
 * @return HW_OK on success, or an error status.
 */
static hw_status_t modbus_master_transmit(modbus_master_t *master,
                                          const modbus_rtu_frame_t *frame) {
  if (master == NULL || frame == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized || master->config.rs485 == NULL) {
    return HW_INVALID_STATE;
  }

  master->last_exception = MODBUS_EXCEPTION_NONE;

  return rs485_transmit(master->config.rs485, frame->data, frame->size);
}

/**
 * @brief Receive a complete Modbus RTU response frame.
 *
 * Polls the RS485 transport until the expected frame is received or
 * the configured response timeout expires.
 *
 * @param[in,out] master Initialized Modbus master instance.
 * @param[out] frame Received response frame.
 * @param[in] expected_size Expected response frame size in bytes.
 *
 * @return HW_OK on success, or an error status.
 */
static hw_status_t modbus_master_receive(modbus_master_t *master,
                                         modbus_rtu_frame_t *frame,
                                         uint16_t expected_size) {
  if (master == NULL || frame == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (master->config.rs485 == NULL || !master->config.rs485->initialized) {
    return HW_INVALID_STATE;
  }

  if (expected_size < 5 || expected_size > MODBUS_RTU_MAX_ADU_SIZE) {
    return HW_INVALID_ARG;
  }

  if (expected_size > sizeof(frame->data)) {
    return HW_INVALID_ARG;
  }

  frame->size = 0;

  uint16_t target_size = 3;

  const uint64_t start_time =
      master->config.get_time_us(master->config.timing_context);

  const uint64_t timeout_us =
      (uint64_t)master->config.response_timeout_ms * 1000ULL;

  while (frame->size < target_size) {
    uint16_t received = 0;

    uint16_t remaining = target_size - frame->size;

    hw_status_t status = rs485_receive(
        master->config.rs485, &frame->data[frame->size], remaining, &received);

    if (status != HW_OK) {
      return status;
    }

    if (received > remaining) {
      return HW_IOERR;
    }

    frame->size += received;

    if (frame->size >= 3 && target_size == 3) {
      target_size = (frame->data[1] & 0x80) ? 5 : expected_size;
    }

    if (frame->size >= target_size) {
      break;
    }

    const uint64_t current_time =
        master->config.get_time_us(master->config.timing_context);

    if (current_time < start_time ||
        (current_time - start_time) >= timeout_us) {
      return HW_TIMEOUT;
    }

    master->config.delay_us(master->config.timing_context, 100);
  }

  return HW_OK;
}

/**
 * @brief Validate a Modbus RTU response.
 *
 * Checks the frame CRC, slave address, function code, frame size,
 * and expected byte count. Modbus exception responses are recorded
 * in the master instance.
 *
 * @param master Pointer to the initialized Modbus master.
 * @param frame Pointer to the received response frame.
 * @param function_code Expected Modbus function code.
 * @param expected_byte_count Expected response data byte count.
 *
 * @return HW_OK if the response is valid, HW_IOERR if validation
 *         fails or the slave returns an exception, or another
 *         applicable hardware status.
 */
static hw_status_t modbus_master_validate_response(
    modbus_master_t *master, const modbus_rtu_frame_t *frame,
    uint8_t function_code, uint8_t expected_byte_count) {
  if (master == NULL || frame == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (!modbus_rtu_validate_frame(frame) || frame->size < 5) {
    return HW_IOERR;
  }

  if (frame->data[0] != master->config.slave_address) {
    return HW_IOERR;
  }

  if (frame->data[1] == (uint8_t)(function_code | 0x80U)) {
    if (frame->size != 5U) {
      return HW_IOERR;
    }

    switch (frame->data[2]) {
    case MODBUS_EXCEPTION_ILLEGAL_FUNCTION:
    case MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS:
    case MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE:
    case MODBUS_EXCEPTION_SLAVE_DEVICE_FAILURE:
    case MODBUS_EXCEPTION_ACKNOWLEDGE:
    case MODBUS_EXCEPTION_SLAVE_DEVICE_BUSY:
    case MODBUS_EXCEPTION_MEMORY_PARITY_ERROR:
    case MODBUS_EXCEPTION_GATEWAY_PATH_UNAVAILABLE:
    case MODBUS_EXCEPTION_GATEWAY_TARGET_FAILED:
      master->last_exception = (modbus_exception_t)frame->data[2];
      return HW_IOERR;

    default:
      return HW_IOERR;
    }
  }

  if (frame->data[1] != function_code) {
    return HW_IOERR;
  }

  if (frame->size != (uint16_t)(expected_byte_count + 5U)) {
    return HW_IOERR;
  }

  if (frame->data[2] != expected_byte_count) {
    return HW_IOERR;
  }

  return HW_OK;
}

/**
 * @brief Validate a Modbus RTU exception response.
 *
 * Checks the response frame, slave address, exception function code,
 * and exception code. Records recognized exceptions in the master.
 *
 * @param[in,out] master Initialized Modbus master instance.
 * @param[in] frame Received exception response.
 * @param[in] function_code Original request function code.
 *
 * @return HW_OK if this is a valid exception response,
 *         HW_IOERR if the response is invalid.
 */
static hw_status_t
modbus_master_validate_exception(modbus_master_t *master,
                                 const modbus_rtu_frame_t *frame,
                                 uint8_t function_code) {
  if (master == NULL || frame == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (!modbus_rtu_validate_frame(frame) || frame->size != 5U) {
    return HW_IOERR;
  }

  if (frame->data[0] != master->config.slave_address ||
      frame->data[1] != (uint8_t)(function_code | 0x80U)) {
    return HW_IOERR;
  }

  switch (frame->data[2]) {
  case MODBUS_EXCEPTION_ILLEGAL_FUNCTION:
  case MODBUS_EXCEPTION_ILLEGAL_DATA_ADDRESS:
  case MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE:
  case MODBUS_EXCEPTION_SLAVE_DEVICE_FAILURE:
  case MODBUS_EXCEPTION_ACKNOWLEDGE:
  case MODBUS_EXCEPTION_SLAVE_DEVICE_BUSY:
  case MODBUS_EXCEPTION_MEMORY_PARITY_ERROR:
  case MODBUS_EXCEPTION_GATEWAY_PATH_UNAVAILABLE:
  case MODBUS_EXCEPTION_GATEWAY_TARGET_FAILED:
    master->last_exception = (modbus_exception_t)frame->data[2];
    return HW_OK;

  default:
    return HW_IOERR;
  }
}

/**
 * Public API
 */

hw_status_t modbus_master_init(modbus_master_t *master,
                               const modbus_master_config_t *config) {
  if (master == NULL || config == NULL) {
    return HW_NULLPTR;
  }

  if (master->initialized) {
    return HW_ALREADY_INITIALIZED;
  }

  if (config->rs485 == NULL) {
    return HW_NULLPTR;
  }

  if (!config->rs485->initialized) {
    return HW_INVALID_STATE;
  }

  if (config->baud_rate == 0 || config->response_timeout_ms == 0 ||
      config->slave_address == 0 || config->slave_address > 247 ||
      config->get_time_us == NULL || config->delay_us == NULL) {
    return HW_INVALID_ARG;
  }

  memcpy(&master->config, config, sizeof(*config));

  master->last_exception = MODBUS_EXCEPTION_NONE;

  master->initialized = 1;

  return HW_OK;
}

hw_status_t modbus_master_deinit(modbus_master_t *master) {
  if (master == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  memset(master, 0, sizeof(*master));

  return HW_OK;
}

/**
 * @brief Get the last Modbus exception reported by the slave.
 *
 * Returns the last recognized exception code recorded by the master.
 *
 * @param[in] master Initialized Modbus master instance.
 *
 * @return Last recorded Modbus exception, or MODBUS_EXCEPTION_NONE
 *         if master is NULL or not initialized.
 */
modbus_exception_t
modbus_master_get_last_exception(const modbus_master_t *master) {
  if (master == NULL || !master->initialized) {
    return MODBUS_EXCEPTION_NONE;
  }

  return master->last_exception;
}

hw_status_t modbus_master_read_coils(modbus_master_t *master, uint16_t address,
                                     uint16_t count, uint8_t *coils) {
  if (master == NULL || coils == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (count == 0 || count > 2000) {
    return HW_INVALID_ARG;
  }

  if ((uint32_t)address + count - 1U > UINT16_MAX) {
    return HW_INVALID_ARG;
  }

  const uint8_t request_data[6] = {
      master->config.slave_address, MODBUS_FC_READ_COILS,
      (uint8_t)(address >> 8),      (uint8_t)(address & 0xFFU),
      (uint8_t)(count >> 8),        (uint8_t)(count & 0xFFU)};

  modbus_rtu_frame_t request = {0};
  modbus_rtu_frame_t response = {0};

  hw_status_t status =
      modbus_rtu_build_frame(&request, request_data, sizeof(request_data));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_transmit(master, &request);

  if (status != HW_OK) {
    return status;
  }

  const uint8_t expected_byte_count = (uint8_t)((count + 7U) / 8U);

  status = modbus_master_receive(master, &response,
                                 (uint16_t)(expected_byte_count + 5U));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_validate_response(
      master, &response, MODBUS_FC_READ_COILS, expected_byte_count);

  if (status != HW_OK) {
    return status;
  }

  for (uint16_t i = 0; i < count; i++) {
    const uint16_t byte_index = i / 8U;
    const uint8_t bit_index = (uint8_t)(i % 8U);

    coils[i] = (uint8_t)((response.data[3U + byte_index] >> bit_index) & 0x01U);
  }

  return HW_OK;
}

hw_status_t modbus_master_read_discrete_inputs(modbus_master_t *master,
                                               uint16_t address, uint16_t count,
                                               uint8_t *inputs) {
  if (master == NULL || inputs == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (count == 0 || count > 2000) {
    return HW_INVALID_ARG;
  }

  if ((uint32_t)address + count - 1U > UINT16_MAX) {
    return HW_INVALID_ARG;
  }

  const uint8_t byte_count = (uint8_t)((count + 7U) / 8U);

  const uint8_t request_data[6] = {
      master->config.slave_address, MODBUS_FC_READ_DISCRETE_INPUTS,
      (uint8_t)(address >> 8),      (uint8_t)(address & 0xFFU),
      (uint8_t)(count >> 8),        (uint8_t)(count & 0xFFU)};

  modbus_rtu_frame_t request;
  modbus_rtu_frame_t response;

  hw_status_t status =
      modbus_rtu_build_frame(&request, request_data, sizeof(request_data));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_transmit(master, &request);

  if (status != HW_OK) {
    return status;
  }

  status =
      modbus_master_receive(master, &response, (uint16_t)(byte_count + 5U));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_validate_response(
      master, &response, MODBUS_FC_READ_DISCRETE_INPUTS, byte_count);

  if (status != HW_OK) {
    return status;
  }

  for (uint16_t i = 0; i < count; i++) {
    const uint16_t byte_index = i / 8U;
    const uint8_t bit_index = (uint8_t)(i % 8U);

    inputs[i] =
        (uint8_t)((response.data[3U + byte_index] >> bit_index) & 0x01U);
  }

  return HW_OK;
}

hw_status_t modbus_master_read_holding_registers(modbus_master_t *master,
                                                 uint16_t address,
                                                 uint16_t count,
                                                 uint16_t *registers) {
  if (master == NULL || registers == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (count == 0 || count > 125) {
    return HW_INVALID_ARG;
  }

  if ((uint32_t)address + count - 1U > UINT16_MAX) {
    return HW_INVALID_ARG;
  }

  const uint8_t request_data[6] = {
      master->config.slave_address, MODBUS_FC_READ_HOLDING_REGISTERS,
      (uint8_t)(address >> 8),      (uint8_t)(address & 0xFFU),
      (uint8_t)(count >> 8),        (uint8_t)(count & 0xFFU)};

  modbus_rtu_frame_t request = {0};
  modbus_rtu_frame_t response = {0};

  hw_status_t status =
      modbus_rtu_build_frame(&request, request_data, sizeof(request_data));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_transmit(master, &request);

  if (status != HW_OK) {
    return status;
  }

  const uint8_t expected_byte_count = (uint8_t)(count * 2U);

  status = modbus_master_receive(master, &response,
                                 (uint16_t)(expected_byte_count + 5U));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_validate_response(
      master, &response, MODBUS_FC_READ_HOLDING_REGISTERS, expected_byte_count);

  if (status != HW_OK) {
    return status;
  }

  for (uint16_t i = 0; i < count; i++) {
    registers[i] = (((uint16_t)response.data[3U + (i * 2U)] << 8) |
                    response.data[4U + (i * 2U)]);
  }

  return HW_OK;
}

hw_status_t modbus_master_read_input_registers(modbus_master_t *master,
                                               uint16_t address, uint16_t count,
                                               uint16_t *registers) {
  if (master == NULL || registers == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (count == 0 || count > 125) {
    return HW_INVALID_ARG;
  }

  if ((uint32_t)address + count - 1U > UINT16_MAX) {
    return HW_INVALID_ARG;
  }

  const uint8_t request_data[6] = {
      master->config.slave_address, MODBUS_FC_READ_INPUT_REGISTERS,
      (uint8_t)(address >> 8),      (uint8_t)(address & 0xFFU),
      (uint8_t)(count >> 8),        (uint8_t)(count & 0xFFU)};

  modbus_rtu_frame_t request = {0};
  modbus_rtu_frame_t response = {0};

  hw_status_t status =
      modbus_rtu_build_frame(&request, request_data, sizeof(request_data));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_transmit(master, &request);

  if (status != HW_OK) {
    return status;
  }

  const uint8_t expected_byte_count = (uint8_t)(count * 2U);

  status = modbus_master_receive(master, &response,
                                 (uint16_t)(expected_byte_count + 5U));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_validate_response(
      master, &response, MODBUS_FC_READ_INPUT_REGISTERS, expected_byte_count);

  if (status != HW_OK) {
    return status;
  }

  for (uint16_t i = 0; i < count; i++) {
    registers[i] = (((uint16_t)response.data[3U + (i * 2U)] << 8) |
                    response.data[4U + (i * 2U)]);
  }

  return HW_OK;
}

hw_status_t modbus_master_write_single_coil(modbus_master_t *master,
                                            uint16_t address, uint8_t state) {
  if (master == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (state > 1U) {
    return HW_INVALID_ARG;
  }

  const uint16_t coil_value = state ? 0xFF00U : 0x0000U;

  const uint8_t request_data[6] = {
      master->config.slave_address, MODBUS_FC_WRITE_SINGLE_COIL,
      (uint8_t)(address >> 8),      (uint8_t)(address & 0xFFU),
      (uint8_t)(coil_value >> 8),   (uint8_t)(coil_value & 0xFFU)};

  modbus_rtu_frame_t request = {0};
  modbus_rtu_frame_t response = {0};

  hw_status_t status =
      modbus_rtu_build_frame(&request, request_data, sizeof(request_data));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_transmit(master, &request);

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_receive(master, &response, 8U);

  if (status != HW_OK) {
    return status;
  }

  if (response.data[1] == (uint8_t)(MODBUS_FC_WRITE_SINGLE_COIL | 0x80U)) {
    status = modbus_master_validate_exception(master, &response,
                                              MODBUS_FC_WRITE_SINGLE_COIL);

    return (status == HW_OK) ? HW_IOERR : status;
  }

  if (!modbus_rtu_validate_frame(&response) || response.size != 8U) {
    return HW_IOERR;
  }

  if (response.data[0] != master->config.slave_address) {
    return HW_IOERR;
  }

  if (response.data[1] != MODBUS_FC_WRITE_SINGLE_COIL ||
      memcmp(&response.data[2], &request_data[2], 4U) != 0) {
    return HW_IOERR;
  }

  return HW_OK;
}

hw_status_t modbus_master_write_single_register(modbus_master_t *master,
                                                uint16_t address,
                                                uint16_t value) {
  if (master == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  const uint8_t request_data[6] = {
      master->config.slave_address, MODBUS_FC_WRITE_SINGLE_REGISTER,
      (uint8_t)(address >> 8),      (uint8_t)(address & 0xFFU),
      (uint8_t)(value >> 8),        (uint8_t)(value & 0xFFU)};

  modbus_rtu_frame_t request = {0};
  modbus_rtu_frame_t response = {0};

  hw_status_t status =
      modbus_rtu_build_frame(&request, request_data, sizeof(request_data));

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_transmit(master, &request);

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_receive(master, &response, 8U);

  if (status != HW_OK) {
    return status;
  }

  if (response.data[1] == (uint8_t)(MODBUS_FC_WRITE_SINGLE_REGISTER | 0x80U)) {
    status = modbus_master_validate_exception(master, &response,
                                              MODBUS_FC_WRITE_SINGLE_REGISTER);
    return (status == HW_OK) ? HW_IOERR : status;
  }

  if (!modbus_rtu_validate_frame(&response) || response.size != 8U) {
    return HW_IOERR;
  }

  if (response.data[0] != request_data[0] ||
      response.data[1] != MODBUS_FC_WRITE_SINGLE_REGISTER ||
      memcmp(&response.data[2], &request_data[2], 4U) != 0) {
    return HW_IOERR;
  }

  return HW_OK;
}

hw_status_t modbus_master_write_multiple_coils(modbus_master_t *master,
                                               uint16_t address, uint16_t count,
                                               const uint8_t *coils) {
  if (master == NULL || coils == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (count == 0U || count > 1968U) {
    return HW_INVALID_ARG;
  }

  if ((uint32_t)address + count - 1U > UINT16_MAX) {
    return HW_INVALID_ARG;
  }

  const uint8_t byte_count = (uint8_t)((count + 7U) / 8U);

  uint8_t request_data[MODBUS_RTU_MAX_PDU_SIZE] = {0};

  request_data[0] = master->config.slave_address;
  request_data[1] = MODBUS_FC_WRITE_MULTIPLE_COILS;
  request_data[2] = (uint8_t)(address >> 8);
  request_data[3] = (uint8_t)(address & 0xFFU);
  request_data[4] = (uint8_t)(count >> 8);
  request_data[5] = (uint8_t)(count & 0xFFU);
  request_data[6] = byte_count;

  for (uint16_t i = 0; i < count; i++) {
    if (coils[i] > 1U) {
      return HW_INVALID_ARG;
    }

    if (coils[i] != 0U) {
      request_data[7U + (i / 8U)] |= (uint8_t)(1U << (i % 8U));
    }
  }

  const uint16_t request_size = (uint16_t)(7U + byte_count);

  modbus_rtu_frame_t request = {0};
  modbus_rtu_frame_t response = {0};

  hw_status_t status =
      modbus_rtu_build_frame(&request, request_data, request_size);

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_transmit(master, &request);

  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_receive(master, &response, 8U);

  if (status != HW_OK) {
    return status;
  }

  if (response.data[1] == (uint8_t)(request_data[1] | 0x80U)) {
    status =
        modbus_master_validate_exception(master, &response, request_data[1]);
    return (status == HW_OK) ? HW_IOERR : status;
  }

  if (!modbus_rtu_validate_frame(&response) || response.size != 8U) {
    return HW_IOERR;
  }

  if (response.data[0] != request_data[0] ||
      response.data[1] != request_data[1] ||
      response.data[2] != request_data[2] ||
      response.data[3] != request_data[3] ||
      response.data[4] != request_data[4] ||
      response.data[5] != request_data[5]) {
    return HW_IOERR;
  }

  return HW_OK;
}

hw_status_t modbus_master_write_multiple_registers(modbus_master_t *master,
                                                   uint16_t address,
                                                   uint16_t count,
                                                   const uint16_t *registers) {
  if (master == NULL || registers == NULL) {
    return HW_NULLPTR;
  }

  if (!master->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (count == 0U || count > 123U) {
    return HW_INVALID_ARG;
  }

  if ((uint32_t)address + count - 1U > UINT16_MAX) {
    return HW_INVALID_ARG;
  }

  const uint8_t byte_count = (uint8_t)(count * 2U);

  uint8_t request_data[MODBUS_RTU_MAX_PDU_SIZE] = {0};

  request_data[0] = master->config.slave_address;
  request_data[1] = MODBUS_FC_WRITE_MULTIPLE_REGISTERS;
  request_data[2] = (uint8_t)(address >> 8);
  request_data[3] = (uint8_t)(address & 0xFFU);
  request_data[4] = (uint8_t)(count >> 8);
  request_data[5] = (uint8_t)(count & 0xFFU);
  request_data[6] = byte_count;

  for (uint16_t i = 0; i < count; i++) {
    request_data[7U + (i * 2U)] = (uint8_t)(registers[i] >> 8);

    request_data[8U + (i * 2U)] = (uint8_t)(registers[i] & 0xFFU);
  }

  const uint16_t request_size = (uint16_t)(7U + byte_count);

  modbus_rtu_frame_t request = {0};
  modbus_rtu_frame_t response = {0};

  hw_status_t status =
      modbus_rtu_build_frame(&request, request_data, request_size);
  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_transmit(master, &request);
  if (status != HW_OK) {
    return status;
  }

  status = modbus_master_receive(master, &response, 8U);
  if (status != HW_OK) {
    return status;
  }

  if (response.data[1] == (uint8_t)(request_data[1] | 0x80U)) {
    status =
        modbus_master_validate_exception(master, &response, request_data[1]);
    return (status == HW_OK) ? HW_IOERR : status;
  }

  if (!modbus_rtu_validate_frame(&response) || response.size != 8U) {
    return HW_IOERR;
  }

  if (response.data[0] != request_data[0] ||
      response.data[1] != request_data[1] ||
      response.data[2] != request_data[2] ||
      response.data[3] != request_data[3] ||
      response.data[4] != request_data[4] ||
      response.data[5] != request_data[5]) {
    return HW_IOERR;
  }

  return HW_OK;
}
