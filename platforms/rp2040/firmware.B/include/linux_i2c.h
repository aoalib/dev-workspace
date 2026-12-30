#ifndef LINUX_I2C_H
#define LINUX_I2C_H 1

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus


#include "hw_interface.h"
#include "hw_status.h"

typedef struct {
	int fd; 
	hw_interface_t interface; 
} linux_i2c_t;


#define LINUX_I2C_INITIALIZER \
	{ .fd = -1 }

/**
 * Open a Linux I2C device.
 */
hw_status_t linux_i2c_open(linux_i2c_t *bus, const char *device_path);

/**
 * Close a Linux I2C device.
 */ 
hw_status_t linux_i2c_close(linux_i2c_t *bus);

/**
 * Obtain the generic I2C interface.
 */
hw_interface_handle_t linux_i2c_get_interface(linux_i2c_t *bus);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // !LINUX_I2C_H
