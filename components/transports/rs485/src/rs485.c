
/**
 * @file rs485.c
 * @brief Generic half-duplex RS485 transport implementation.
 */

#include <stddef.h>

#include "rs485.h"

/**
 * @brief Validate an initialized RS485 transport.
 *
 * @param[in] rs485 Transport instance.
 *
 * @return HW_OK if valid, otherwise an error status.
 */
static hw_status_t rs485_validate(const rs485_t *rs485) {
  if (rs485 == NULL) {
    return HW_NULLPTR;
  }

  if (!rs485->initialized) {
    return HW_NOT_INITIALIZED;
  }

  if (rs485->uart == NULL || rs485->gpio == NULL) {
    return HW_NULLPTR;
  }

  return HW_OK;
}

/**
 * @brief Set the RS485 transceiver to receive mode.
 *
 * DE is active-high and RE is active-low. Therefore, both signals
 * must be LOW to receive.
 *
 * @param[in,out] rs485 Transport instance.
 *
 * @return HW_OK on success, otherwise an error status.
 */
static hw_status_t rs485_set_receive_mode(rs485_t *rs485) {
  hw_status_t status;

  status = hw_gpio_set_level(rs485->gpio, rs485->de_pin, HW_GPIO_LEVEL_LOW);
  if (status != HW_OK) {
    return status;
  }

  if (!rs485->de_re_connected) {
    status = hw_gpio_set_level(rs485->gpio, rs485->re_pin, HW_GPIO_LEVEL_LOW);
    if (status != HW_OK) {
      return status;
    }
  }

  return HW_OK;
}

/**
 * @brief Set the RS485 transceiver to transmit mode.
 *
 * DE is active-high and RE is active-low. Therefore, both signals
 * must be HIGH to transmit without receiving local bus data.
 *
 * @param[in,out] rs485 Transport instance.
 *
 * @return HW_OK on success, otherwise an error status.
 */
static hw_status_t rs485_set_transmit_mode(rs485_t *rs485) {
  hw_status_t status;

  if (!rs485->de_re_connected) {
    status = hw_gpio_set_level(rs485->gpio, rs485->re_pin, HW_GPIO_LEVEL_HIGH);
    if (status != HW_OK) {
      return status;
    }
  }

  status = hw_gpio_set_level(rs485->gpio, rs485->de_pin, HW_GPIO_LEVEL_HIGH);
  if (status != HW_OK) {
    return status;
  }

  return HW_OK;
}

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
hw_status_t rs485_init(rs485_t *rs485, const rs485_config_t *config) {
  hw_status_t status;
  hw_gpio_config_t gpio_config[2] = {{.mode = HW_GPIO_MODE_OUTPUT,
                                      .pull = HW_GPIO_PULL_NONE,
                                      .initial_level = HW_GPIO_LEVEL_LOW},
                                     {.mode = HW_GPIO_MODE_INPUT,
                                      .pull = HW_GPIO_PULL_NONE,
                                      .initial_level = HW_GPIO_LEVEL_LOW}};

  if (rs485 == NULL || config == NULL) {
    return HW_NULLPTR;
  }

  if (rs485->initialized) {
    return HW_INVALID_STATE;
  }

  if (config->uart == NULL || config->gpio == NULL) {
    return HW_NULLPTR;
  }

  if (config->uart->type != HW_INTERFACE_TYPE_UART ||
      config->gpio->type != HW_INTERFACE_TYPE_GPIO) {
    return HW_INVALID_ARG;
  }

  rs485->uart = config->uart;
  rs485->gpio = config->gpio;
  rs485->de_pin = config->de_pin;
  rs485->re_pin = config->re_pin;
  rs485->de_re_connected = config->de_re_connected;
  rs485->initialized = false;

  status = hw_gpio_configure(rs485->gpio, rs485->de_pin, &gpio_config[0]);
  if (status != HW_OK) {
    return status;
  }

  if (!rs485->de_re_connected) {
    status = hw_gpio_configure(rs485->gpio, rs485->re_pin, &gpio_config[0]);
    if (status != HW_OK) {
      (void)hw_gpio_configure(rs485->gpio, config->de_pin, &gpio_config[1]);
      return status;
    }
  }

  status = rs485_set_receive_mode(rs485);
  if (status != HW_OK) {
    (void)hw_gpio_configure(rs485->gpio, rs485->de_pin, &gpio_config[1]);

    if (!rs485->de_re_connected) {
      (void)hw_gpio_configure(rs485->gpio, rs485->re_pin, &gpio_config[1]);
    }

    return status;
  }

  rs485->initialized = true;

  return HW_OK;
}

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
hw_status_t rs485_deinit(rs485_t *rs485) {
  hw_status_t status;

  status = rs485_validate(rs485);
  if (status != HW_OK) {
    return status;
  }

  status = rs485_set_receive_mode(rs485);
  if (status != HW_OK) {
    return status;
  }

  rs485->initialized = false;
  rs485->uart = NULL;
  rs485->gpio = NULL;
  rs485->de_pin = 0;
  rs485->re_pin = 0;
  rs485->de_re_connected = false;

  return HW_OK;
}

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
hw_status_t rs485_transmit(rs485_t *rs485, const uint8_t *data, uint16_t size) {
  hw_status_t status;
  hw_status_t receive_status;

  status = rs485_validate(rs485);
  if (status != HW_OK) {
    return status;
  }

  if (data == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0) {
    return HW_INVALID_ARG;
  }

  status = rs485_set_transmit_mode(rs485);
  if (status != HW_OK) {
    (void)rs485_set_receive_mode(rs485);
    return status;
  }

  status = hw_uart_write(rs485->uart, data, size);

  /*
   * Always attempt to restore receive mode, even if transmission fails.
   */
  receive_status = rs485_set_receive_mode(rs485);

  if (status != HW_OK) {
    return status;
  }

  return receive_status;
}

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
                          uint16_t *received) {
  hw_status_t status;

  status = rs485_validate(rs485);
  if (status != HW_OK) {
    return status;
  }

  if (data == NULL || received == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0) {
    return HW_INVALID_ARG;
  }

  return hw_uart_read(rs485->uart, data, size, received);
}
