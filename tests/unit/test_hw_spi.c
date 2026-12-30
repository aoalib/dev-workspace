/**
 * @file test_hw_spi.c
 * @brief Host-side tests for hw_spi: dispatch, driver status passthrough,
 *        and rejection of bad arguments and interfaces.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "hw_spi.h"

/* Exits non-zero on failure, so compile_tests sees it. */
#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr)) {                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);          \
      exit(EXIT_FAILURE);                                                      \
    }                                                                          \
  } while (0)

/** Records what reached the driver. */
typedef struct {
  uint32_t call_count;
  hw_spi_config_t last_config;
  hw_spi_transfer_t last_transfer;
  hw_status_t return_status;
} mock_spi_t;

static hw_status_t mock_spi_transfer(void *context,
                                     const hw_spi_config_t *config,
                                     const hw_spi_transfer_t *transfer) {
  mock_spi_t *mock = context;

  mock->call_count++;
  mock->last_config = *config;
  mock->last_transfer = *transfer;
  return mock->return_status;
}

static const hw_spi_ops_t mock_spi_ops = {.transfer = mock_spi_transfer};

static const hw_spi_config_t test_config = {.clock_hz = 1000000U,
                                            .mode = HW_SPI_MODE_0,
                                            .bit_order = HW_SPI_MSB_FIRST,
                                            .chip_select = 0U};

static void setup_spi(mock_spi_t *mock, hw_interface_t *interface) {
  *mock = (mock_spi_t){.return_status = HW_OK};
  interface->type = HW_INTERFACE_TYPE_SPI;
  interface->ops = &mock_spi_ops;
  interface->context = mock;
}

/** Runs one valid transfer and checks it arrives unchanged. */
static void check_dispatch(const uint8_t *tx, uint8_t *rx) {
  mock_spi_t mock;
  hw_interface_t interface;
  const hw_spi_transfer_t transfer = {.tx_data = tx, .rx_data = rx, .size = 2U};
  setup_spi(&mock, &interface);

  CHECK(hw_spi_transfer(&interface, &test_config, &transfer) == HW_OK);
  CHECK(mock.call_count == 1U);
  CHECK(mock.last_config.clock_hz == test_config.clock_hz);
  CHECK(mock.last_config.mode == test_config.mode);
  CHECK(mock.last_config.bit_order == test_config.bit_order);
  CHECK(mock.last_config.chip_select == test_config.chip_select);
  CHECK(mock.last_transfer.tx_data == tx);
  CHECK(mock.last_transfer.rx_data == rx);
  CHECK(mock.last_transfer.size == 2U);
}

static void test_spi_transfer_directions(void) {
  const uint8_t tx[] = {0x01, 0x02};
  uint8_t rx[2] = {0};

  check_dispatch(tx, rx);   /* full duplex */
  check_dispatch(tx, NULL); /* transmit only */
  check_dispatch(NULL, rx); /* receive only */
}

static void test_spi_error_propagation(void) {
  mock_spi_t mock;
  hw_interface_t interface;
  uint8_t rx[1] = {0};
  const hw_spi_transfer_t transfer = {.rx_data = rx, .size = 1U};
  setup_spi(&mock, &interface);
  mock.return_status = HW_IOERR;

  CHECK(hw_spi_transfer(&interface, &test_config, &transfer) == HW_IOERR);
  CHECK(mock.call_count == 1U);
}

static void test_spi_invalid_arguments(void) {
  mock_spi_t mock;
  hw_interface_t interface;
  uint8_t rx[1] = {0};
  const hw_spi_transfer_t valid = {.rx_data = rx, .size = 1U};
  const hw_spi_transfer_t empty = {.rx_data = rx, .size = 0U};
  const hw_spi_transfer_t no_buffers = {.size = 1U};
  setup_spi(&mock, &interface);

  CHECK(hw_spi_transfer(NULL, &test_config, &valid) == HW_NULLPTR);
  CHECK(hw_spi_transfer(&interface, NULL, &valid) == HW_NULLPTR);
  CHECK(hw_spi_transfer(&interface, &test_config, NULL) == HW_NULLPTR);
  CHECK(hw_spi_transfer(&interface, &test_config, &empty) == HW_INVALID_ARG);
  CHECK(hw_spi_transfer(&interface, &test_config, &no_buffers) ==
        HW_INVALID_ARG);
  CHECK(mock.call_count == 0U);
}

static void test_spi_invalid_interface(void) {
  static const hw_spi_ops_t empty_ops = {0};
  mock_spi_t mock;
  hw_interface_t interface;
  uint8_t rx[1] = {0};
  const hw_spi_transfer_t transfer = {.rx_data = rx, .size = 1U};
  setup_spi(&mock, &interface);

  interface.type = HW_INTERFACE_TYPE_I2C;
  CHECK(hw_spi_transfer(&interface, &test_config, &transfer) == HW_INVALID_ARG);

  interface.type = HW_INTERFACE_TYPE_SPI;
  interface.ops = NULL;
  CHECK(hw_spi_transfer(&interface, &test_config, &transfer) ==
        HW_NOT_INITIALIZED);

  interface.ops = &empty_ops;
  CHECK(hw_spi_transfer(&interface, &test_config, &transfer) ==
        HW_NOT_SUPPORTED);
  CHECK(mock.call_count == 0U);
}

#define RUN(test)                                                              \
  do {                                                                         \
    test();                                                                    \
    printf("PASS: %s\n", #test);                                               \
  } while (0)

int main(void) {
  RUN(test_spi_transfer_directions);
  RUN(test_spi_error_propagation);
  RUN(test_spi_invalid_arguments);
  RUN(test_spi_invalid_interface);
  printf("\nAll SPI tests passed.\n");
  return EXIT_SUCCESS;
}
