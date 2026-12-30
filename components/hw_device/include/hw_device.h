/**
 * @file hw_device.h
 * @brief Static registry and lifecycle for hardware drivers.
 *
 * REGISTERED <-> INITIALIZED via init/deinit. Not thread-safe or ISR-safe.
 *
 * A "bad handle" is zeroed, out of range, unregistered or stale.
 */
#ifndef HW_DEVICE_H
#define HW_DEVICE_H 1

#include <stdint.h>

#include "hw_handle.h"
#include "hw_ops.h"
#include "hw_status.h"

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/** Pool size, 1 to 65535. Override identically for every file in the build. */
#ifndef HW_DEVICE_MAX_INSTANCES
#define HW_DEVICE_MAX_INSTANCES 8U
#endif

/** Device lifecycle states. */
typedef enum {
  HW_DEVICE_STATE_UNREGISTERED = 0, /**< Not in the pool. */
  HW_DEVICE_STATE_REGISTERED,       /**< In the pool, not yet usable. */
  HW_DEVICE_STATE_INITIALIZED,      /**< Ready for reset, read and write. */
  HW_DEVICE_STATE_ERROR,            /**< Reserved; never set. */
} hw_device_state_t;

/** Registration parameters. The pointers are stored, not copied. */
typedef struct {
  const char *name;    /**< Required. */
  const hw_ops_t *ops; /**< Required. */
  void *context;       /**< Optional driver data. */
} hw_device_config_t;

/**
 * Claim a free slot.
 *
 * @param[in]  config Name, operations and context.
 * @param[out] handle New handle; zeroed if the config is rejected or the
 *                    pool is full.
 * @return HW_OK, HW_NULLPTR (either argument NULL), HW_INVALID_ARG (name or
 *         ops NULL) or HW_NO_MEMORY.
 */
hw_status_t hw_device_register(const hw_device_config_t *config,
                               hw_handle_t *handle);

/**
 * REGISTERED -> INITIALIZED.
 *
 * @return HW_INVALID_ARG, HW_INVALID_STATE, HW_NOT_SUPPORTED or the driver's
 *         status. The state changes only on HW_OK.
 */
hw_status_t hw_device_init(hw_handle_t handle);

/**
 * INITIALIZED -> REGISTERED. Succeeds if the driver has no deinit.
 *
 * @return HW_OK, HW_INVALID_ARG, HW_INVALID_STATE or the driver's status.
 *         The state changes only on HW_OK.
 */
hw_status_t hw_device_deinit(hw_handle_t handle);

/**
 * Free the slot of a REGISTERED device and invalidate its handles.
 *
 * @return HW_OK, HW_INVALID_ARG or HW_INVALID_STATE (deinit first).
 */
hw_status_t hw_device_unregister(hw_handle_t handle);

/**
 * Reset an INITIALIZED device.
 *
 * @return HW_INVALID_ARG, HW_INVALID_STATE, HW_NOT_SUPPORTED or the driver's
 *         status.
 */
hw_status_t hw_device_reset(hw_handle_t handle);

/**
 * Read from an INITIALIZED device.
 *
 * @return HW_INVALID_ARG (bad handle, NULL data or zero size),
 *         HW_INVALID_STATE, HW_NOT_SUPPORTED or the driver's status.
 */
hw_status_t hw_device_read(hw_handle_t handle, void *data, uint32_t size);

/** Write to an INITIALIZED device. Same results as hw_device_read(). */
hw_status_t hw_device_write(hw_handle_t handle, const void *data,
                            uint32_t size);

/** @return The context pointer, or NULL for a bad handle. */
void *hw_device_get_context(hw_handle_t handle);

/** @return The name, or NULL for a bad handle. */
const char *hw_device_get_name(hw_handle_t handle);

/** @return The state; UNREGISTERED for a bad handle. */
hw_device_state_t hw_device_get_state(hw_handle_t handle);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !HW_DEVICE_H
