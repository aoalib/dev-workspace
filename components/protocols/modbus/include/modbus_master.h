/**
 * @file modbus_master.h
 * @brief Modbus RTU master interface.
 */

#ifndef MODBUS_MASTER_H
#define MODBUS_MASTER_H 1

#include <stdint.h>

#include "hw_status.h"

#include "modbus_rtu.h"
#include "rs485.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Callback used to retrieve the current monotonic time.
 *
 * The returned time must be expressed in microseconds.
 * It should be monotonic and must not move backwards.
 *
 * @param context User-provided timing context.
 *
 * @return Current monotonic time in microseconds.
 */
typedef uint64_t (*modbus_time_us_fn)(void *context);

/**
 * @brief Callback used to introduce a delay.
 *
 * Delays execution for the specified duration.
 *
 * @param context User-provided timing context.
 * @param duration_us Delay duration in microseconds.
 */
typedef void (*modbus_delay_us_fn)(void *context, uint32_t duration_us);

/**
 * @brief Modbus master configuration.
 *
 * Contains the RS485 transport, slave address, and timing callbacks.
 */
typedef struct {
  /** @brief Initialized RS485 transport used for communication. */
  rs485_t *rs485;

  /** @brief UART baud rate used for RTU timing calculations. */
  uint32_t baud_rate;

  /** @brief Maximum time to wait for a slave response, in milliseconds. */
  uint32_t response_timeout_ms;

  /** @brief Modbus slave address (1-247). */
  uint8_t slave_address;

  /** @brief Callback providing monotonic time in microseconds. */
  modbus_time_us_fn get_time_us;

  /** @brief Callback providing microsecond delays. */
  modbus_delay_us_fn delay_us;

  /** @brief User context passed to timing callbacks. */
  void *timing_context;

} modbus_master_config_t;

/**
 * @brief Modbus master instance.
 *
 * Stores the master configuration, initialization state,
 * and the most recently received Modbus exception.
 *
 * Must be zero-initialized before its first initialization.
 */
typedef struct {
  /** @brief Active master configuration. */
  modbus_master_config_t config;

  /** @brief Stores modbus exceptions seperately. */
  modbus_exception_t last_exception;

  /** @brief Indicates whether the master is initialized. */
  uint8_t initialized;

} modbus_master_t;

/**
 * @brief Initialize a Modbus master instance.
 *
 * Validates the supplied configuration and associates it with
 * the master instance.
 *
 * The RS485 transport must already be initialized before
 * initializing the Modbus master. The master does not initialize
 * or deinitialize the underlying RS485 transport
 *
 * @param master Pointer to the master instance.
 * @param config Pointer to the master configuration.
 *
 * @return HW_OK on success.
 * @return HW_NULLPTR if master or config is NULL.
 * @return HW_INVALID_ARG if the configuration is invalid.
 * @return HW_ALREADY_INITIALIZED if the master is already initialized.
 */
hw_status_t modbus_master_init(modbus_master_t *master,
                               const modbus_master_config_t *config);

/**
 * @brief Deinitialize a Modbus master instance.
 *
 * Clears the stored configuration and initialization state.
 * Does not deinitialize or unregister the underlying UART or GPIO
 * devices.
 *
 * @param master Pointer to the master instance.
 *
 * @return HW_OK on success.
 * @return HW_NULLPTR if master is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 */
hw_status_t modbus_master_deinit(modbus_master_t *master);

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
modbus_master_get_last_exception(const modbus_master_t *master);

/**
 * @brief Read coils from a Modbus slave.
 *
 * Reads consecutive coils starting at the specified address.
 * Each coil is stored as one byte in the output array (0 = OFF, 1 = ON).
 *
 * @param master Pointer to an initialized Modbus master.
 * @param address Starting coil address.
 * @param count Number of coils to read (1-2000).
 * @param coils Output array receiving the coil states.
 *
 * @return HW_OK on success.
 * @return HW_NULLPTR if master or coils is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 * @return HW_INVALID_ARG if count is outside the supported range.
 * @return HW_TIMEOUT if the slave does not respond in time.
 * @return Other hardware or communication error codes on failure.
 */
hw_status_t modbus_master_read_coils(modbus_master_t *master, uint16_t address,
                                     uint16_t count, uint8_t *coils);

/**
 * @brief Read the state of discrete inputs from a Modbus slave.
 *
 * Reads consecutive discrete inputs starting at the specified address.
 * Each input is stored as one byte in the output array (0 = LOW, 1 = HIGH).
 *
 * @param master Pointer to an initialized Modbus master.
 * @param address Starting discrete input address.
 * @param count Number of discrete inputs to read (1-2000).
 * @param inputs Output array receiving the input states.
 *
 * @return HW_OK on success.
 * @return HW_NULLPTR if master or inputs is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 * @return HW_INVALID_ARG if count is outside the supported range.
 * @return HW_TIMEOUT if the slave does not respond in time.
 * @return Other hardware or communication error codes on failure.
 */
hw_status_t modbus_master_read_discrete_inputs(modbus_master_t *master,
                                               uint16_t address, uint16_t count,
                                               uint8_t *inputs);

/**
 * @brief Read holding registers from a Modbus slave.
 *
 * Reads consecutive 16-bit holding registers starting at the
 * specified address.
 *
 * @param master Pointer to an initialized Modbus master.
 * @param address Starting holding register address.
 * @param count Number of registers to read (1-125).
 * @param registers Output array receiving the register values.
 *
 * @return HW_OK on success.
 * @return HW_NULLPTR if master or registers is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 * @return HW_INVALID_ARG if count is outside the supported range.
 * @return HW_TIMEOUT if the slave does not respond in time.
 * @return Other hardware or communication error codes on failure.
 */
hw_status_t modbus_master_read_holding_registers(modbus_master_t *master,
                                                 uint16_t address,
                                                 uint16_t count,
                                                 uint16_t *registers);

/**
 * @brief Read input registers from a Modbus slave.
 *
 * Reads consecutive 16-bit input registers starting at the
 * specified address.
 *
 * @param master Pointer to an initialized Modbus master.
 * @param address Starting input register address.
 * @param count Number of registers to read (1-125).
 * @param registers Output array receiving the register values.
 *
 * @return HW_OK on success.
 * @return HW_NULLPTR if master or registers is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 * @return HW_INVALID_ARG if count is outside the supported range.
 * @return HW_TIMEOUT if the slave does not respond in time.
 * @return Other hardware or communication error codes on failure.
 */
hw_status_t modbus_master_read_input_registers(modbus_master_t *master,
                                               uint16_t address, uint16_t count,
                                               uint16_t *registers);

/**
 * @brief Write a single coil on a Modbus slave.
 *
 * Sends a Write Single Coil (0x05) request to switch the
 * specified coil ON or OFF.
 *
 * @param master Pointer to an initialized Modbus master instance.
 * @param address Coil address to write.
 * @param state Coil state: 0 for OFF or 1 for ON.
 *
 * @return HW_OK if the coil was written successfully.
 * @return HW_NULLPTR if master is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 * @return HW_INVALID_ARG if state is not 0 or 1.
 * @return HW_TIMEOUT if the slave does not respond in time.
 * @return HW_IOERR if the response is invalid or communication fails.
 * @return Other hardware error codes from the UART or GPIO interfaces.
 */
hw_status_t modbus_master_write_single_coil(modbus_master_t *master,
                                            uint16_t address, uint8_t state);

/**
 * @brief Write a single holding register on a Modbus slave.
 *
 * Sends a Write Single Register (0x06) request containing
 * the specified 16-bit register value.
 *
 * @param master Pointer to an initialized Modbus master instance.
 * @param address Holding register address to write.
 * @param value 16-bit value to write to the register.
 *
 * @return HW_OK if the register was written successfully.
 * @return HW_NULLPTR if master is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 * @return HW_TIMEOUT if the slave does not respond in time.
 * @return HW_IOERR if the response is invalid or communication fails.
 * @return Other hardware error codes from the UART or GPIO interfaces.
 */
hw_status_t modbus_master_write_single_register(modbus_master_t *master,
                                                uint16_t address,
                                                uint16_t value);

/**
 * @brief Write multiple coils on a Modbus slave.
 *
 * Sends a Write Multiple Coils (0x0F) request containing
 * the requested coil states.
 *
 * Each input element must contain either 0 (OFF) or 1 (ON).
 * The first coil is packed into bit 0 of the first data byte.
 *
 * @param master Pointer to an initialized Modbus master instance.
 * @param address Starting coil address.
 * @param count Number of coils to write (1-1968).
 * @param coils Input array containing at least count coil states.
 *
 * @return HW_OK if the coils were written successfully.
 * @return HW_NULLPTR if master or coils is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 * @return HW_INVALID_ARG if count or a coil state is invalid.
 * @return HW_TIMEOUT if the slave does not respond in time.
 * @return HW_IOERR if the response is invalid or communication fails.
 * @return Other hardware error codes from the UART or GPIO interfaces.
 */
hw_status_t modbus_master_write_multiple_coils(modbus_master_t *master,
                                               uint16_t address, uint16_t count,
                                               const uint8_t *coils);

/**
 * @brief Write multiple holding registers on a Modbus slave.
 *
 * Sends a Write Multiple Registers (0x10) request containing
 * the specified 16-bit register values.
 *
 * Register values are encoded in big-endian byte order.
 *
 * @param master Pointer to an initialized Modbus master instance.
 * @param address Starting holding register address.
 * @param count Number of registers to write (1-123).
 * @param registers Input array containing at least count register values.
 *
 * @return HW_OK if the registers were written successfully.
 * @return HW_NULLPTR if master or registers is NULL.
 * @return HW_NOT_INITIALIZED if the master is not initialized.
 * @return HW_INVALID_ARG if count is outside the supported range.
 * @return HW_TIMEOUT if the slave does not respond in time.
 * @return HW_IOERR if the response is invalid or communication fails.
 * @return Other hardware error codes from the UART or GPIO interfaces.
 */
hw_status_t modbus_master_write_multiple_registers(modbus_master_t *master,
                                                   uint16_t address,
                                                   uint16_t count,
                                                   const uint16_t *registers);

#ifdef __cplusplus
}
#endif

#endif // MODBUS_MASTER_H
