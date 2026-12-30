#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <linux/i2c-dev.h>
#include <linux/i2c.h>

#include "hw_i2c.h"
#include "linux_i2c.h"

static hw_status_t linux_i2c_map_error(void) {
  if (errno == EBUSY) {
    return HW_BUSY;
  }
  if (errno == EINVAL) {
    return HW_INVALID_ARG;
  }
  return HW_IOERR;
}

static hw_status_t linux_i2c_write_op(void *context, uint8_t address,
                                      const uint8_t *data, uint16_t size) {
  linux_i2c_t *bus = context;

  if (bus == NULL || bus->fd < 0) {
    return HW_NOT_INITIALIZED;
  }

  struct i2c_msg msg = {
      .addr = address, .flags = 0, .len = size, .buf = (uint8_t *)data};
  struct i2c_rdwr_ioctl_data request = {.msgs = &msg, .nmsgs = 1};

  int result = ioctl(bus->fd, I2C_RDWR, &request);

  if (result < 0) {
    return linux_i2c_map_error();
  }

  if (result != 1) {
    return HW_IOERR;
  }

  return HW_OK;
}

static hw_status_t linux_i2c_read_op(void *context, uint8_t address,
                                     uint8_t *data, uint16_t size) {

  linux_i2c_t *bus = context;

  if (bus == NULL || bus->fd < 0) {
    return HW_NOT_INITIALIZED;
  }

  struct i2c_msg msg = {
      .addr = address, .flags = I2C_M_RD, .len = size, .buf = data};
  struct i2c_rdwr_ioctl_data request = {.msgs = &msg, .nmsgs = 1};

  int result = ioctl(bus->fd, I2C_RDWR, &request);

  if (result < 0) {
    return linux_i2c_map_error();
  }

  if (result != 1) {
    return HW_IOERR;
  }

  return HW_OK;
}

static hw_status_t linux_i2c_write_read_op(void *context, uint8_t address,
                                           const uint8_t *write_data,
                                           uint16_t write_size,
                                           uint8_t *read_data,
                                           uint16_t read_size) {
  linux_i2c_t *bus = context;

  if (bus == NULL || bus->fd < 0) {
    return HW_NOT_INITIALIZED;
  }

  struct i2c_msg msgs[2] = {
      {.addr = address,
       .flags = 0,
       .len = write_size,
       .buf = (uint8_t *)write_data},
      {.addr = address, .flags = I2C_M_RD, .len = read_size, .buf = read_data},
  };

  struct i2c_rdwr_ioctl_data request = {.msgs = msgs, .nmsgs = 2};

  int result = ioctl(bus->fd, I2C_RDWR, &request);

  if (result < 0) {
    return linux_i2c_map_error();
  }

  if (result != 2) {
    return HW_IOERR;
  }

  return HW_OK;
}

static const hw_i2c_ops_t linux_i2c_ops = {
    .write = linux_i2c_write_op,
    .read = linux_i2c_read_op,
    .write_read = linux_i2c_write_read_op,
};

hw_status_t linux_i2c_open(linux_i2c_t *bus, const char *device_path) {
  if (bus == NULL || device_path == NULL) {
    return HW_NULLPTR;
  }

  if (bus->fd >= 0) {
    return HW_ALREADY_INITIALIZED;
  }

  int fd = open(device_path, O_RDWR);

  if (fd < 0) {
    return linux_i2c_map_error();
  }

  bus->fd = fd;
  bus->interface.type = HW_INTERFACE_TYPE_I2C;
  bus->interface.ops = &linux_i2c_ops;
  bus->interface.context = bus;

  return HW_OK;
}

hw_status_t linux_i2c_close(linux_i2c_t *bus) {
  if (bus == NULL) {
    return HW_NULLPTR;
  }

  if (bus->fd < 0) {
    return HW_NOT_INITIALIZED;
  }

  /* Close exactly once. The fd is released even if close reports an error. */
  const int result = close(bus->fd);

  bus->fd = -1;
  bus->interface.type = HW_INTERFACE_TYPE_NONE;
  bus->interface.ops = NULL;
  bus->interface.context = NULL;

  if (result < 0) {
    return HW_IOERR;
  }

  return HW_OK;
}

hw_interface_handle_t linux_i2c_get_interface(linux_i2c_t *bus) {
  if (bus == NULL || bus->fd < 0) {
    return NULL;
  }

  return &bus->interface;
}
