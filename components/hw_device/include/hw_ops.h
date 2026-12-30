/**
 * @file hw_ops.h
 * @brief Driver operations table.
 */
#ifndef HW_OPS_H
#define HW_OPS_H 1

#include <stdint.h>

#include "hw_handle.h"
#include "hw_status.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * Callbacks implemented by a driver. Any entry may be NULL. A missing deinit
 * counts as success; any other missing callback yields HW_NOT_SUPPORTED.
 *
 * Use hw_device_get_context() to reach per-device data. Callbacks must not
 * call init, deinit or unregister on their own handle. The table must stay
 * valid while any device uses it.
 */
typedef struct {
  /** Bring the device up. HW_OK moves it to INITIALIZED. */
  hw_status_t (*init)(hw_handle_t handle);
  /** Tear the device down. HW_OK moves it back to REGISTERED. */
  hw_status_t (*deinit)(hw_handle_t handle);
  /** Reset the hardware. The framework state does not change. */
  hw_status_t (*reset)(hw_handle_t handle);
  /** Fill @p data with @p size bytes. Never called with NULL or 0. */
  hw_status_t (*read)(hw_handle_t handle, void *data, uint32_t size);
  /** Consume @p size bytes from @p data. Never called with NULL or 0. */
  hw_status_t (*write)(hw_handle_t handle, const void *data, uint32_t size);
} hw_ops_t;

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !HW_OPS_H
