/**
 * @file hw_handle.h
 * @brief Value handle used to refer to a registered device.
 */
#ifndef HW_HANDLE_H
#define HW_HANDLE_H 1

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * Identifies a pool slot and the registration occupying it. A handle goes
 * stale once its device is unregistered, and a zeroed handle is never valid.
 * Copy it freely; treat the fields as private.
 */
typedef struct {
  uint16_t slot;       /**< Position in the static device pool. */
  uint32_t generation; /**< Which allocation of that slot this refers to. */
} hw_handle_t;

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !HW_HANDLE_H
