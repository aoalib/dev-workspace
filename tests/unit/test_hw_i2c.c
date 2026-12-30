/**
 * @file test_hw_i2c.c
 * @brief Host-side tests for hw_i2c: dispatch, driver status passthrough,
 *        and rejection of bad arguments and interfaces.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "hw_i2c.h"

/* Like assert(), but never compiled out. */
#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr)) {                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);          \
      exit(EXIT_FAILURE);                                                      \
    }                                                                          \
  } while (0)

/** Records the arguments and call counts of each operation. */
typedef struct {
  uint8_t address;
  const uint8_t *write_data;
  uint16_t write_size;
  uint8_t *read_data;
  uint16_t read_size;
  uint32_t write_calls;
  uint32_t read_calls;
  uint32_t write_read_calls;
  hw_status_t return_status;
} mock_i2c_t;

static hw_status_t mock_i2c_write(void *context, uint8_t address,
                                  const uint8_t *data, uint16_t size) {
  mock_i2c_t *mock = context;

  mock->address = address;
  mock->write_data = data;
  mock->write_size = size;
  mock->write_calls++;
  return mock->return_status;
}

static hw_status_t mock_i2c_read(void *context, uint8_t address, uint8_t *data,
                                 uint16_t size) {
  mock_i2c_t *mock = context;

  mock->address = address;
  mock->read_data = data;
  mock->read_size = size;
  mock->read_calls++;
  return mock->return_status;
}

static hw_status_t mock_i2c_write_read(void *context, uint8_t address,
                                       const uint8_t *write_data,
                                       uint16_t write_size, uint8_t *read_data,
                                       uint16_t read_size) {
  mock_i2c_t *mock = context;

  mock->address = address;
  mock->write_data = write_data;
  mock->write_size = write_size;
  mock->read_data = read_data;
  mock->read_size = read_size;
  mock->write_read_calls++;
  return mock->return_status;
}

static const hw_i2c_ops_t mock_i2c_ops = {.write = mock_i2c_write,
                                          .read = mock_i2c_read,
                                          .write_read = mock_i2c_write_read};

static void setup_mock_i2c(hw_interface_t *interface, mock_i2c_t *mock) {
  *mock = (mock_i2c_t){.return_status = HW_OK};
  interface->type = HW_INTERFACE_TYPE_I2C;
  interface->ops = &mock_i2c_ops;
  interface->context = mock;
}

static void test_i2c_write(void) {
  hw_interface_t interface;
  mock_i2c_t mock;
  const uint8_t data[] = {0x01, 0xC3, 0x83};
  setup_mock_i2c(&interface, &mock);

  CHECK(hw_i2c_write(&interface, 0x48, data, sizeof(data)) == HW_OK);
  CHECK(mock.write_calls == 1U);
  CHECK(mock.read_calls + mock.write_read_calls == 0U);
  CHECK(mock.address == 0x48);
  CHECK(mock.write_data == data);
  CHECK(mock.write_size == sizeof(data));
}

static void test_i2c_read(void) {
  hw_interface_t interface;
  mock_i2c_t mock;
  uint8_t data[2] = {0};
  setup_mock_i2c(&interface, &mock);

  CHECK(hw_i2c_read(&interface, 0x48, data, sizeof(data)) == HW_OK);
  CHECK(mock.read_calls == 1U);
  CHECK(mock.write_calls + mock.write_read_calls == 0U);
  CHECK(mock.address == 0x48);
  CHECK(mock.read_data == data);
  CHECK(mock.read_size == sizeof(data));
}

static void test_i2c_write_read(void) {
  hw_interface_t interface;
  mock_i2c_t mock;
  const uint8_t reg[] = {0x01};
  uint8_t data[2] = {0};
  setup_mock_i2c(&interface, &mock);

  CHECK(hw_i2c_write_read(&interface, 0x48, reg, sizeof(reg), data,
                          sizeof(data)) == HW_OK);
  CHECK(mock.write_read_calls == 1U);
  CHECK(mock.write_calls + mock.read_calls == 0U);
  CHECK(mock.address == 0x48);
  CHECK(mock.write_data == reg);
  CHECK(mock.write_size == sizeof(reg));
  CHECK(mock.read_data == data);
  CHECK(mock.read_size == sizeof(data));
}

static void test_i2c_error_propagation(void) {
  hw_interface_t interface;
  mock_i2c_t mock;
  uint8_t byte = 0U;
  setup_mock_i2c(&interface, &mock);
  mock.return_status = HW_IOERR;

  CHECK(hw_i2c_write(&interface, 0x48, &byte, 1U) == HW_IOERR);
  CHECK(hw_i2c_read(&interface, 0x48, &byte, 1U) == HW_IOERR);
  CHECK(hw_i2c_write_read(&interface, 0x48, &byte, 1U, &byte, 1U) == HW_IOERR);
}

/** Calls all three operations and expects the same result from each. */
static void check_all(hw_interface_handle_t handle, uint8_t address,
                      uint8_t *buffer, uint16_t size, hw_status_t expected) {
  CHECK(hw_i2c_write(handle, address, buffer, size) == expected);
  CHECK(hw_i2c_read(handle, address, buffer, size) == expected);
  CHECK(hw_i2c_write_read(handle, address, buffer, size, buffer, size) ==
        expected);
}

static void test_i2c_invalid_arguments(void) {
  hw_interface_t interface;
  mock_i2c_t mock;
  uint8_t byte = 0U;
  setup_mock_i2c(&interface, &mock);

  check_all(NULL, 0x48, &byte, 1U, HW_NULLPTR);
  check_all(&interface, 0x48, NULL, 1U, HW_NULLPTR);
  check_all(&interface, 0x48, &byte, 0U, HW_INVALID_ARG);
  check_all(&interface, 0x80, &byte, 1U, HW_INVALID_ARG);

  CHECK(mock.write_calls + mock.read_calls + mock.write_read_calls == 0U);

  /* 0x7F is the highest 7-bit address and must be accepted. */
  check_all(&interface, 0x7F, &byte, 1U, HW_OK);
}

static void test_i2c_invalid_interface(void) {
  static const hw_i2c_ops_t empty_ops = {0};
  hw_interface_t interface;
  mock_i2c_t mock;
  uint8_t byte = 0U;
  setup_mock_i2c(&interface, &mock);

  interface.type = (hw_interface_type_t)(HW_INTERFACE_TYPE_I2C + 1);
  check_all(&interface, 0x48, &byte, 1U, HW_INVALID_ARG);

  interface.type = HW_INTERFACE_TYPE_I2C;
  interface.ops = NULL;
  check_all(&interface, 0x48, &byte, 1U, HW_NOT_INITIALIZED);

  interface.ops = &empty_ops;
  check_all(&interface, 0x48, &byte, 1U, HW_NOT_SUPPORTED);

  CHECK(mock.write_calls + mock.read_calls + mock.write_read_calls == 0U);
}

/** write_read validates each buffer and size on its own. */
static void test_write_read_validation(void) {
  hw_interface_t interface;
  mock_i2c_t mock;
  const uint8_t tx[] = {0x01};
  uint8_t rx[2] = {0};
  setup_mock_i2c(&interface, &mock);

  CHECK(hw_i2c_write_read(&interface, 0x48, NULL, 1U, rx, sizeof(rx)) ==
        HW_NULLPTR);
  CHECK(hw_i2c_write_read(&interface, 0x48, tx, sizeof(tx), NULL, 2U) ==
        HW_NULLPTR);
  CHECK(hw_i2c_write_read(&interface, 0x48, tx, 0U, rx, sizeof(rx)) ==
        HW_INVALID_ARG);
  CHECK(hw_i2c_write_read(&interface, 0x48, tx, sizeof(tx), rx, 0U) ==
        HW_INVALID_ARG);

  CHECK(mock.write_read_calls == 0U);
}

#define RUN(test)                                                              \
  do {                                                                         \
    test();                                                                    \
    printf("PASS: %s\n", #test);                                               \
  } while (0)

int main(void) {
  RUN(test_i2c_write);
  RUN(test_i2c_read);
  RUN(test_i2c_write_read);
  RUN(test_i2c_error_propagation);
  RUN(test_i2c_invalid_arguments);
  RUN(test_i2c_invalid_interface);
  RUN(test_write_read_validation);
  printf("\nAll I2C tests passed.\n");
  return EXIT_SUCCESS;
}
