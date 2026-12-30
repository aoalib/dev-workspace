/**
 * @file hw_status.h
 * @brief Status codes shared by the framework and its drivers.
 */
#ifndef HW_STATUS_H
#define HW_STATUS_H 1

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/**
 * Zero is success, negative values are failures. Driver callbacks may return
 * any of these; the framework passes them to the caller unchanged.
 */
typedef enum {
  HW_OK = 0x00,                   /**< Operation successful */
  HW_ERROR = -0x01,               /**< Generic error */
  HW_INVALID_ARG = -0x02,         /**< Invalid argument or bad handle */
  HW_INVALID_STATE = -0x03,       /**< Call not allowed in this state */
  HW_NOT_INITIALIZED = -0x04,     /**< For driver use */
  HW_ALREADY_INITIALIZED = -0x05, /**< For driver use */
  HW_NO_MEMORY = -0x06,           /**< Device pool is full */
  HW_TIMEOUT = -0x07,             /**< Operation timed out */
  HW_NOT_SUPPORTED = -0x08,       /**< Driver has no such callback */
  HW_BUSY = -0x09,                /**< Resource busy */
  HW_IOERR = -0x0a,               /**< Hardware communication error */
  HW_NULLPTR = -0x0b              /**< Unexpected NULL pointer */
} hw_status_t;

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !HW_STATUS_H
