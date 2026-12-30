/**
 * @file test_hw_uart.c
 * @brief Host-side tests for hw_uart: dispatch, driver status passthrough,
 *        short reads, and rejection of bad arguments and interfaces.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "hw_uart.h"

#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr)) {                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);          \
      exit(EXIT_FAILURE);                                                      \
    }                                                                          \
  } while (0)

/** Records the arguments and call counts of each operation. */
typedef struct {
  const uint8_t *write_data;
  uint16_t write_size;
  uint8_t *read_data;
  uint16_t read_size;
  uint16_t available; /**< Bytes a read reports as received. */
  uint32_t write_calls;
  uint32_t read_calls;
  hw_status_t return_status;
} mock_uart_t;

static hw_status_t mock_uart_write(void *context, const uint8_t *data,
                                   uint16_t size) {
  mock_uart_t *mock = context;

  mock->write_data = data;
  mock->write_size = size;
  mock->write_calls++;
  return mock->return_status;
}

static hw_status_t mock_uart_read(void *context, uint8_t *data, uint16_t size,
                                  uint16_t *received) {
  mock_uart_t *mock = context;

  mock->read_data = data;
  mock->read_size = size;
  mock->read_calls++;
  *received = (mock->available < size) ? mock->available : size;
  return mock->return_status;
}

static const hw_uart_ops_t mock_uart_ops = {.write = mock_uart_write,
                                            .read = mock_uart_read};

static void setup_mock_uart(hw_interface_t *interface, mock_uart_t *mock) {
  *mock = (mock_uart_t){.return_status = HW_OK};
  interface->type = HW_INTERFACE_TYPE_UART;
  interface->ops = &mock_uart_ops;
  interface->context = mock;
}

static void test_uart_write(void) {
  hw_interface_t interface;
  mock_uart_t mock;
  const uint8_t data[] = {0x55, 0xAA, 0x0D};
  setup_mock_uart(&interface, &mock);

  CHECK(hw_uart_write(&interface, data, sizeof(data)) == HW_OK);
  CHECK(mock.write_calls == 1U);
  CHECK(mock.read_calls == 0U);
  CHECK(mock.write_data == data);
  CHECK(mock.write_size == sizeof(data));
}

static void test_uart_read(void) {
  hw_interface_t interface;
  mock_uart_t mock;
  uint8_t data[4] = {0};
  uint16_t received = 0U;
  setup_mock_uart(&interface, &mock);
  mock.available = 2U;

  CHECK(hw_uart_read(&interface, data, sizeof(data), &received) == HW_OK);
  CHECK(mock.read_calls == 1U);
  CHECK(mock.write_calls == 0U);
  CHECK(mock.read_data == data);
  CHECK(mock.read_size == sizeof(data));
  CHECK(received == 2U); /* short read */

  mock.available = 0U;
  CHECK(hw_uart_read(&interface, data, sizeof(data), &received) == HW_OK);
  CHECK(received == 0U); /* nothing waiting */
}

static void test_uart_error_propagation(void) {
  hw_interface_t interface;
  mock_uart_t mock;
  uint8_t byte = 0U;
  uint16_t received = 0U;
  setup_mock_uart(&interface, &mock);
  mock.return_status = HW_IOERR;

  CHECK(hw_uart_write(&interface, &byte, 1U) == HW_IOERR);
  CHECK(hw_uart_read(&interface, &byte, 1U, &received) == HW_IOERR);
}

static void test_uart_invalid_arguments(void) {
  hw_interface_t interface;
  mock_uart_t mock;
  uint8_t byte = 0U;
  uint16_t received = 99U;
  setup_mock_uart(&interface, &mock);

  CHECK(hw_uart_write(NULL, &byte, 1U) == HW_NULLPTR);
  CHECK(hw_uart_write(&interface, NULL, 1U) == HW_NULLPTR);
  CHECK(hw_uart_write(&interface, &byte, 0U) == HW_INVALID_ARG);

  CHECK(hw_uart_read(NULL, &byte, 1U, &received) == HW_NULLPTR);
  CHECK(received == 0U); /* never left stale */
  CHECK(hw_uart_read(&interface, NULL, 1U, &received) == HW_NULLPTR);
  CHECK(hw_uart_read(&interface, &byte, 1U, NULL) == HW_NULLPTR);
  CHECK(hw_uart_read(&interface, &byte, 0U, &received) == HW_INVALID_ARG);

  CHECK(mock.write_calls + mock.read_calls == 0U);
}

static void test_uart_invalid_interface(void) {
  static const hw_uart_ops_t empty_ops = {0};
  hw_interface_t interface;
  mock_uart_t mock;
  uint8_t byte = 0U;
  uint16_t received = 0U;
  setup_mock_uart(&interface, &mock);

  interface.type = HW_INTERFACE_TYPE_I2C;
  CHECK(hw_uart_write(&interface, &byte, 1U) == HW_INVALID_ARG);
  CHECK(hw_uart_read(&interface, &byte, 1U, &received) == HW_INVALID_ARG);

  interface.type = HW_INTERFACE_TYPE_UART;
  interface.ops = NULL;
  CHECK(hw_uart_write(&interface, &byte, 1U) == HW_NOT_INITIALIZED);
  CHECK(hw_uart_read(&interface, &byte, 1U, &received) == HW_NOT_INITIALIZED);

  interface.ops = &empty_ops;
  CHECK(hw_uart_write(&interface, &byte, 1U) == HW_NOT_SUPPORTED);
  CHECK(hw_uart_read(&interface, &byte, 1U, &received) == HW_NOT_SUPPORTED);

  CHECK(mock.write_calls + mock.read_calls == 0U);
}

#define RUN(test)                                                              \
  do {                                                                         \
    test();                                                                    \
    printf("PASS: %s\n", #test);                                               \
  } while (0)

int main(void) {
  RUN(test_uart_write);
  RUN(test_uart_read);
  RUN(test_uart_error_propagation);
  RUN(test_uart_invalid_arguments);
  RUN(test_uart_invalid_interface);
  printf("\nAll UART tests passed.\n");
  return EXIT_SUCCESS;
}
