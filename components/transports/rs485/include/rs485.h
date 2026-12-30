
/**
 * @file rs485.h
 * @brief Generic half-duplex RS485 transport interface.
 */

#ifndef RS485_H
#define RS485_H 1

#include <stdbool.h>
#include <stdint.h>

#include "hw_gpio.h"
#include "hw_interface.h"
#include "hw_status.h"
#include "hw_uart.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief RS485 transport configuration.
 *
 * DE and RE may be connected to the same GPIO or controlled independently.
 * RE is active-low, while DE is active-high.
 */
typedef struct {
  /** UART interface used for serial communication. */
  hw_interface_handle_t uart;

  /** GPIO interface used for transceiver direction control. */
  hw_interface_handle_t gpio;

  /** GPIO pin connected to the transceiver's DE input. */
  uint32_t de_pin;

  /** GPIO pin connected to the transceiver's RE input. */
  uint32_t re_pin;

  /**
   * True when DE and RE are physically connected to the same GPIO.
   *
   * When true, re_pin is ignored. The shared GPIO is controlled using
   * the DE pin configuration.
   */
  bool de_re_connected;
} rs485_config_t;

/**
 * @brief RS485 transport state.
 */
typedef struct {
  /** UART interface used by this transport. */
  hw_interface_handle_t uart;

  /** GPIO interface used by this transport. */
  hw_interface_handle_t gpio;

  /** DE GPIO pin. */
  uint32_t de_pin;

  /** RE GPIO pin. */
  uint32_t re_pin;

  /** Whether DE and RE share one GPIO. */
  bool de_re_connected;

  /** Whether the transport has been initialized. */
  bool initialized;
} rs485_t;

/**
 * @brief Initialize an RS485 transport.
 *
 * Configures the transceiver direction pins and places the transceiver
 * into receive mode.
 *
 * @param[out] rs485 Transport instance to initialize.
 * @param[in] config Transport configuration.
 *
 * @return HW_OK on success, or an error status.
 */
hw_status_t rs485_init(rs485_t *rs485, const rs485_config_t *config);

/**
 * @brief Deinitialize an RS485 transport.
 *
 * Places the transceiver into receive mode before marking the transport
 * uninitialized.
 *
 * @param[in,out] rs485 Initialized transport instance.
 *
 * @return HW_OK on success, or an error status.
 */
hw_status_t rs485_deinit(rs485_t *rs485);

/**
 * @brief Transmit data over the RS485 bus.
 *
 * Enables the transceiver driver, transmits the complete buffer, waits
 * for the UART transmission to finish, and returns the transceiver
 * to receive mode.
 *
 * @param[in,out] rs485 Initialized transport instance.
 * @param[in] data Data buffer to transmit.
 * @param[in] size Number of bytes to transmit.
 *
 * @return HW_OK on success, or an error status.
 */
hw_status_t rs485_transmit(rs485_t *rs485, const uint8_t *data, uint16_t size);

/**
 * @brief Receive available data from the RS485 bus.
 *
 * Reads currently available UART data without blocking.
 *
 * @param[in,out] rs485 Initialized transport instance.
 * @param[out] data Buffer receiving the data.
 * @param[in] size Maximum number of bytes to receive.
 * @param[out] received Number of bytes actually received.
 *
 * @return HW_OK on success, or an error status.
 */
hw_status_t rs485_receive(rs485_t *rs485, uint8_t *data, uint16_t size,
                          uint16_t *received);

#ifdef __cplusplus
}
#endif

#endif /* RS485_H */
