/**
 * @file hw_device.h
 * @brief ...
 */
#ifndef HW_INTERFACE_H
#define HW_INTERFACE_H 1

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

typedef enum {
  HW_INTERFACE_TYPE_NONE = 0,
  HW_INTERFACE_TYPE_I2C,
  HW_INTERFACE_TYPE_SPI,
  HW_INTERFACE_TYPE_UART,
  HW_INTERFACE_TYPE_GPIO,
} hw_interface_type_t;

typedef struct hw_interface {
  hw_interface_type_t type;
  const void *ops;
  void *context;
} hw_interface_t;

typedef hw_interface_t *hw_interface_handle_t;

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !HW_INTERFACE_H
