/**
 * @file hw_uart.h
 * @brief Generic UART interface. Line settings (baud, parity, stop bits) are
 *        the backend's job when it opens the port.
 */
#ifndef HW_UART_H
#define HW_UART_H 1

#include <stdint.h>

#include "hw_interface.h"
#include "hw_status.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/** Backend operations. Either entry may be NULL if unsupported. */
typedef struct {
  /** Send all @p size bytes, or return an error. */
  hw_status_t (*write)(void *context, const uint8_t *data, uint16_t size);
  /** Copy up to @p size available bytes and set @p received. Non-blocking. */
  hw_status_t (*read)(void *context, uint8_t *data, uint16_t size,
                      uint16_t *received);
} hw_uart_ops_t;

/**
 * Send a buffer.
 *
 * @return HW_NULLPTR (NULL interface or data), HW_INVALID_ARG (zero size or
 *         not a UART), HW_NOT_INITIALIZED (no ops), HW_NOT_SUPPORTED or the
 *         backend's status.
 */
hw_status_t hw_uart_write(hw_interface_handle_t interface, const uint8_t *data,
                          uint16_t size);

/**
 * @brief Receive available bytes from a UART.
 *
 * Receive whatever is available, up to @p size bytes. A UART has no message
 * boundaries, so receiving fewer bytes than requested is normal.
 *
 * @param[in] interface Initialized UART interface handle.
 * @param[out] data Buffer receiving the available bytes.
 * @param[in] size Maximum number of bytes to receive.
 * @param[out] received Number of bytes stored in @p data. Zeroed before the
 *                      backend is called; HW_OK with 0 means nothing was
 *                      waiting.
 *
 * @return As hw_uart_write(); HW_NULLPTR also covers a NULL @p received.
 */
hw_status_t hw_uart_read(hw_interface_handle_t interface, uint8_t *data,
                         uint16_t size, uint16_t *received);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !HW_UART_H
