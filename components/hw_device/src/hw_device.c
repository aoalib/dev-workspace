/**
 * @file hw_device.c
 * @brief Static device pool and lifecycle. API contract: hw_device.h.
 */
#include <stddef.h>
#include <stdint.h>

#include "hw_device_internal.h"

/* Slots are addressed by a uint16_t. */
_Static_assert((HW_DEVICE_MAX_INSTANCES > 0U) &&
                   (HW_DEVICE_MAX_INSTANCES <= UINT16_MAX),
               "HW_DEVICE_MAX_INSTANCES must be 1..65535");

/*
 * Static hardware device pool. Zero-initialised: every slot starts free.
 */
static struct hw_device device_pool[HW_DEVICE_MAX_INSTANCES];

/*
 * Validate a device handle.
 */
static struct hw_device *hw_device_validate(hw_handle_t handle) {
  struct hw_device *device;

  if (handle.generation == 0U) {
    return NULL; // Invalid or uninitialized handle
  }

  if (handle.slot >= HW_DEVICE_MAX_INSTANCES) {
    return NULL; // Slot index is out of range.
  }

  device = &device_pool[handle.slot];

  if (!device->allocated) {
    return NULL; // Device is not allocated.
  }

  if (device->generation != handle.generation) {
    return NULL; // The device generations do not match.
  }

  return device;
}

/*
 * Register a device.
 */
hw_status_t hw_device_register(const hw_device_config_t *config,
                               hw_handle_t *handle) {
  uint16_t i;

  struct hw_device *device;

  if ((config == NULL) || (handle == NULL)) {
    return HW_NULLPTR;
  }

  *handle = (hw_handle_t){0U, 0U};

  if ((config->name == NULL) || (config->ops == NULL)) {
    return HW_INVALID_ARG;
  }

  for (i = 0U; i < HW_DEVICE_MAX_INSTANCES; i++) {
    device = &device_pool[i];

    if (!device->allocated) {
      if (device->generation == 0U) {
        device->generation = 1U;
      }
      device->name = config->name;
      device->ops = config->ops;
      device->context = config->context;
      device->state = HW_DEVICE_STATE_REGISTERED;
      device->allocated = true;

      handle->slot = i;
      handle->generation = device->generation;

      return HW_OK;
    }
  }

  return HW_NO_MEMORY;
}

/*
 * Unregister a device.
 */
hw_status_t hw_device_unregister(hw_handle_t handle) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return HW_INVALID_ARG;
  }

  if (device->state != HW_DEVICE_STATE_REGISTERED) {
    return HW_INVALID_STATE;
  }

  device->name = NULL;
  device->ops = NULL;
  device->context = NULL;
  device->state = HW_DEVICE_STATE_UNREGISTERED;
  device->allocated = false;
  device->generation++;

  if (device->generation == 0U) {
    device->generation = 1U;
  }

  return HW_OK;
}

/*
 * Initialize a device.
 */
hw_status_t hw_device_init(hw_handle_t handle) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return HW_INVALID_ARG;
  }

  if (device->state != HW_DEVICE_STATE_REGISTERED) {
    return HW_INVALID_STATE;
  }

  if (device->ops->init == NULL) {
    return HW_NOT_SUPPORTED;
  }

  const hw_status_t status = device->ops->init(handle);

  if (status == HW_OK) {
    device->state = HW_DEVICE_STATE_INITIALIZED;
  }

  return status;
}

/*
 * Deinitialize a device.
 */
hw_status_t hw_device_deinit(hw_handle_t handle) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return HW_INVALID_ARG;
  }

  if (device->state != HW_DEVICE_STATE_INITIALIZED) {
    return HW_INVALID_STATE;
  }

  /* No callback means there is nothing to tear down. */
  const hw_status_t status =
      (device->ops->deinit == NULL) ? HW_OK : device->ops->deinit(handle);

  if (status == HW_OK) {
    device->state = HW_DEVICE_STATE_REGISTERED;
  }

  return status;
}

/*
 * Reset a device.
 */
hw_status_t hw_device_reset(hw_handle_t handle) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return HW_INVALID_ARG;
  }

  if (device->state != HW_DEVICE_STATE_INITIALIZED) {
    return HW_INVALID_STATE;
  }

  if (device->ops->reset == NULL) {
    return HW_NOT_SUPPORTED;
  }

  return device->ops->reset(handle);
}

/*
 * Read from a device.
 */
hw_status_t hw_device_read(hw_handle_t handle, void *data, uint32_t size) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return HW_INVALID_ARG;
  }

  if (data == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0U) {
    return HW_INVALID_ARG;
  }

  if (device->state != HW_DEVICE_STATE_INITIALIZED) {
    return HW_INVALID_STATE;
  }

  if (device->ops->read == NULL) {
    return HW_NOT_SUPPORTED;
  }

  return device->ops->read(handle, data, size);
}

/*
 * Write to a device.
 */
hw_status_t hw_device_write(hw_handle_t handle, const void *data,
                            uint32_t size) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return HW_INVALID_ARG;
  }

  if (data == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0U) {
    return HW_INVALID_ARG;
  }

  if (device->state != HW_DEVICE_STATE_INITIALIZED) {
    return HW_INVALID_STATE;
  }

  if (device->ops->write == NULL) {
    return HW_NOT_SUPPORTED;
  }

  return device->ops->write(handle, data, size);
}

/*
 * Get device context.
 */
void *hw_device_get_context(hw_handle_t handle) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return NULL;
  }

  return device->context;
}

/*
 * Get device name.
 */
const char *hw_device_get_name(hw_handle_t handle) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return NULL;
  }

  return device->name;
}

/*
 * Get device state.
 */
hw_device_state_t hw_device_get_state(hw_handle_t handle) {
  struct hw_device *device = hw_device_validate(handle);

  if (device == NULL) {
    return HW_DEVICE_STATE_UNREGISTERED;
  }

  return device->state;
}
