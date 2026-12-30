/**
 * @file test_linux_i2c.c
 * @brief Host-side tests for the Linux I2C backend. open, close and ioctl are
 *        replaced below, so no I2C hardware is needed.
 */
#include <errno.h>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "hw_i2c.h"
#include "linux_i2c.h"

#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr)) {                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);          \
      exit(EXIT_FAILURE);                                                      \
    }                                                                          \
  } while (0)

#define BUS_PATH "/dev/i2c-1"
#define MOCK_FD 3

/* ------------------------------------------------------------------------- */
/* Mock system calls                                                         */
/* ------------------------------------------------------------------------- */

static struct {
  unsigned int ioctl_msgs;
  int open_result;
  int close_result;
  int ioctl_result;
  int open_calls;
  int close_calls;
  int ioctl_calls;
  int closed_fd;
  int ioctl_fd;
  uint16_t ioctl_addr[2];
  uint16_t ioctl_flags[2];
  uint16_t ioctl_len[2];
  uint8_t *ioctl_buf[2];
  const char *path;
} mock;

static void mock_reset(void) {
  memset(&mock, 0, sizeof(mock));
  mock.open_result = MOCK_FD;
  mock.close_result = 0;
  mock.ioctl_result = 1;
  mock.closed_fd = -1;
  mock.ioctl_fd = -1;
}

int open(const char *pathname, int flags, ...) {
  (void)flags;
  mock.open_calls++;
  mock.path = pathname;
  if (mock.open_result < 0) {
    errno = ENOENT;
  }
  return mock.open_result;
}

int close(int fd) {
  mock.close_calls++;
  mock.closed_fd = fd;
  if (mock.close_result < 0) {
    errno = EIO;
  }

  return mock.close_result;
}

int ioctl(int fd, unsigned long request, ...) {
  (void)request;
  va_list args;

  va_start(args, request);

  struct i2c_rdwr_ioctl_data *data = va_arg(args, struct i2c_rdwr_ioctl_data *);

  va_end(args);

  mock.ioctl_calls++;
  mock.ioctl_fd = fd;
  mock.ioctl_msgs = data->nmsgs;

  for (unsigned int i = 0; i < data->nmsgs && i < 2U; i++) {
    mock.ioctl_addr[i] = data->msgs[i].addr;
    mock.ioctl_flags[i] = data->msgs[i].flags;
    mock.ioctl_len[i] = data->msgs[i].len;
    mock.ioctl_buf[i] = data->msgs[i].buf;
  }

  if (mock.ioctl_result < 0) {
    errno = EIO;
  }

  return mock.ioctl_result;
}

/* ------------------------------------------------------------------------- */
/* Tests                                                                     */
/* ------------------------------------------------------------------------- */

static void test_linux_i2c_open(void) {
  linux_i2c_t bus = LINUX_I2C_INITIALIZER;
  mock_reset();

  CHECK(linux_i2c_open(&bus, BUS_PATH) == HW_OK);
  CHECK(mock.open_calls == 1);
  CHECK(strcmp(mock.path, BUS_PATH) == 0);
  CHECK(bus.fd == MOCK_FD);
  CHECK(bus.interface.type == HW_INTERFACE_TYPE_I2C);
  CHECK(bus.interface.ops != NULL);
  CHECK(bus.interface.context == &bus);

  linux_i2c_close(&bus);
}

static void test_linux_i2c_open_failure(void) {
  linux_i2c_t bus = LINUX_I2C_INITIALIZER;
  mock_reset();
  mock.open_result = -1;

  CHECK(linux_i2c_open(&bus, BUS_PATH) != HW_OK);
  CHECK(mock.open_calls == 1);
  CHECK(bus.fd < 0);
}

static void test_linux_i2c_open_invalid_arguments(void) {
  linux_i2c_t bus = LINUX_I2C_INITIALIZER;
  mock_reset();

  CHECK(linux_i2c_open(NULL, BUS_PATH) == HW_NULLPTR);
  CHECK(linux_i2c_open(&bus, NULL) == HW_NULLPTR);
  CHECK(mock.open_calls == 0);
}

static void test_linux_i2c_close(void) {
  linux_i2c_t bus = LINUX_I2C_INITIALIZER;
  mock_reset();

  CHECK(linux_i2c_open(&bus, BUS_PATH) == HW_OK);
  CHECK(linux_i2c_close(&bus) == HW_OK);
  CHECK(mock.close_calls == 1);
  CHECK(mock.closed_fd == MOCK_FD);
  CHECK(bus.fd < 0);

  /* A second close must not close the descriptor again. */
  CHECK(linux_i2c_close(&bus) == HW_NOT_INITIALIZED);
  CHECK(mock.close_calls == 1);
  CHECK(linux_i2c_close(NULL) == HW_NULLPTR);
}

static void test_linux_i2c_close_failure(void) {
  linux_i2c_t bus = LINUX_I2C_INITIALIZER;
  mock_reset();

  CHECK(linux_i2c_open(&bus, BUS_PATH) == HW_OK);
  mock.close_result = -1;

  CHECK(linux_i2c_close(&bus) == HW_IOERR);

  CHECK(mock.close_calls == 1);

  /* The bus must be reset even when close fails. */
  CHECK(bus.fd < 0);
  CHECK(bus.interface.type == HW_INTERFACE_TYPE_NONE);
  CHECK(bus.interface.ops == NULL);
  CHECK(bus.interface.context == NULL);

  CHECK(linux_i2c_get_interface(&bus) == NULL);
}

/** open refuses a bus that is already open; get_interface tracks state. */
static void test_linux_i2c_state(void) {
  linux_i2c_t bus = LINUX_I2C_INITIALIZER;
  mock_reset();

  CHECK(linux_i2c_get_interface(&bus) == NULL);
  CHECK(linux_i2c_open(&bus, BUS_PATH) == HW_OK);
  CHECK(linux_i2c_get_interface(&bus) == &bus.interface);
  CHECK(linux_i2c_open(&bus, BUS_PATH) == HW_ALREADY_INITIALIZED);
  CHECK(mock.open_calls == 1);
  CHECK(linux_i2c_close(&bus) == HW_OK);
  CHECK(linux_i2c_get_interface(&bus) == NULL);
}

static void test_linux_i2c_transfers(void) {
  linux_i2c_t bus = LINUX_I2C_INITIALIZER;
  const uint8_t tx[] = {0x01};
  uint8_t rx[2] = {0};
  mock_reset();
  CHECK(linux_i2c_open(&bus, BUS_PATH) == HW_OK);

  /* I2C_RDWR returns the number of messages transferred. */
  int before = mock.ioctl_calls;
  CHECK(hw_i2c_write(&bus.interface, 0x48, tx, sizeof(tx)) == HW_OK);
  CHECK(mock.ioctl_msgs == 1U);
  CHECK(mock.ioctl_addr[0] == 0x48);
  CHECK(mock.ioctl_flags[0] == 0U);
  CHECK(mock.ioctl_len[0] == sizeof(tx));
  CHECK(mock.ioctl_buf[0] == tx);

  CHECK(hw_i2c_read(&bus.interface, 0x48, rx, sizeof(rx)) == HW_OK);
  CHECK(mock.ioctl_msgs == 1U);
  CHECK(mock.ioctl_addr[0] == 0x48);
  CHECK(mock.ioctl_flags[0] == I2C_M_RD);
  CHECK(mock.ioctl_len[0] == sizeof(rx));
  CHECK(mock.ioctl_buf[0] == rx);

  mock.ioctl_result = 2;
  CHECK(hw_i2c_write_read(&bus.interface, 0x48, tx, sizeof(tx), rx,
                          sizeof(rx)) == HW_OK);
  /* One ioctl with two messages gives a repeated start between them. */
  CHECK(mock.ioctl_msgs == 2U);
  CHECK(mock.ioctl_addr[0] == 0x48);
  CHECK(mock.ioctl_addr[1] == 0x48);
  CHECK(mock.ioctl_flags[0] == 0U);
  CHECK(mock.ioctl_flags[1] == I2C_M_RD);
  CHECK(mock.ioctl_len[0] == sizeof(tx));
  CHECK(mock.ioctl_len[1] == sizeof(rx));
  CHECK(mock.ioctl_buf[0] == tx);
  CHECK(mock.ioctl_buf[1] == rx);
  CHECK(mock.ioctl_calls == before + 3);
  CHECK(mock.ioctl_fd == MOCK_FD);

  mock.ioctl_result = -1;
  CHECK(hw_i2c_write(&bus.interface, 0x48, tx, sizeof(tx)) != HW_OK);
  CHECK(hw_i2c_read(&bus.interface, 0x48, rx, sizeof(rx)) != HW_OK);
  CHECK(hw_i2c_write_read(&bus.interface, 0x48, tx, sizeof(tx), rx,
                          sizeof(rx)) != HW_OK);

  /* Incomplete transfers must return HW_IOERR. */
  mock.ioctl_result = 0;

  CHECK(hw_i2c_write(&bus.interface, 0x48, tx, sizeof(tx)) == HW_IOERR);
  CHECK(hw_i2c_read(&bus.interface, 0x48, rx, sizeof(rx)) == HW_IOERR);
  CHECK(hw_i2c_write_read(&bus.interface, 0x48, tx, sizeof(tx), rx,
                          sizeof(rx)) == HW_IOERR);

  linux_i2c_close(&bus);
}

/* ------------------------------------------------------------------------- */
/* Runner                                                                    */
/* ------------------------------------------------------------------------- */

#define RUN(test)                                                              \
  do {                                                                         \
    test();                                                                    \
    printf("PASS: %s\n", #test);                                               \
  } while (0)

int main(void) {
  RUN(test_linux_i2c_open);
  RUN(test_linux_i2c_open_failure);
  RUN(test_linux_i2c_open_invalid_arguments);
  RUN(test_linux_i2c_close);
  RUN(test_linux_i2c_close_failure);
  RUN(test_linux_i2c_transfers);
  RUN(test_linux_i2c_state);
  printf("\nAll Linux I2C tests passed.\n");
  return EXIT_SUCCESS;
}
