/**
 * @file hw_device_internal.h
 * @brief Pool entry layout. Private to the framework.
 */
#ifndef HW_DEVICE_INTERNAL_H
#define HW_DEVICE_INTERNAL_H 1

#include <stdbool.h>
#include <stdint.h>

#include "hw_device.h"

/** One slot of the static device pool. Callers only ever hold a hw_handle_t. */
struct hw_device {
  const char *name;        /**< Device identification. */
  const hw_ops_t *ops;     /**< Driver operations. */
  void *context;           /**< Driver-specific data. */
  hw_device_state_t state; /**< Lifecycle state. */
  uint32_t generation; /**< Bumped on unregister; 0 only before first use. */
  bool allocated;      /**< Slot is in use. */
};

#endif // !HW_DEVICE_INTERNAL_H
