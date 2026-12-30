/**
 * @file test_hw_device.c
 * @brief Host-side tests for the hw_device framework.
 *
 * Covers registration, dispatch to the ops table, argument validation,
 * error propagation, context isolation, stale/forged handles and the
 * static pool limit.
 *
 * Contract under test:
 *  - REGISTERED <-> INITIALIZED via init/deinit. reset/read/write need
 *    INITIALIZED; unregister needs REGISTERED. Else HW_INVALID_STATE.
 *  - A bad, stale or forged handle yields HW_INVALID_ARG.
 *  - Driver status codes are returned unchanged. A failing init/deinit
 *    leaves the state unchanged.
 *  - A missing callback yields HW_NOT_SUPPORTED, except deinit (no-op).
 *  - Allocation is first-free and the generation changes on unregister.
 *
 * Every test starts and ends with an empty pool.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hw_device.h"

/* A guessed capacity would make the pool test lie, so require the real one. */
#ifndef HW_DEVICE_MAX_INSTANCES
#error "HW_DEVICE_MAX_INSTANCES must come from hw_device.h or -D"
#endif

/**
 * Like assert(), but never compiled out. assert(hw_device_register(...))
 * would drop the call itself under -DNDEBUG.
 */
#define CHECK(expr)                                                            \
  do {                                                                         \
    if (!(expr)) {                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);          \
      exit(EXIT_FAILURE);                                                      \
    }                                                                          \
  } while (0)

/* ------------------------------------------------------------------------- */
/* Mock driver                                                               */
/* ------------------------------------------------------------------------- */

/** Per-device state: call counters, one data register, fault injection. */
typedef struct {
  uint32_t init_count;
  uint32_t deinit_count;
  uint32_t reset_count;
  uint32_t read_count;
  uint32_t write_count;
  uint8_t value;
  hw_status_t result; /**< Returned by every callback. */
} mock_ctx_t;

#define MOCK_CTX_INIT                                                          \
  { .value = 0x42U, .result = HW_OK }

static hw_status_t mock_init(hw_handle_t handle) {
  mock_ctx_t *ctx = hw_device_get_context(handle);
  if (ctx == NULL) {
    return HW_NULLPTR;
  }
  ctx->init_count++;
  return ctx->result;
}

static hw_status_t mock_deinit(hw_handle_t handle) {
  mock_ctx_t *ctx = hw_device_get_context(handle);
  if (ctx == NULL) {
    return HW_NULLPTR;
  }
  ctx->deinit_count++;
  return ctx->result;
}

static hw_status_t mock_reset(hw_handle_t handle) {
  mock_ctx_t *ctx = hw_device_get_context(handle);
  if (ctx == NULL) {
    return HW_NULLPTR;
  }
  ctx->reset_count++;
  return ctx->result;
}

/*
 * read/write count the call before looking at the arguments, so a test can
 * prove the framework filtered bad ones. The guard only avoids a crash.
 */
static hw_status_t mock_read(hw_handle_t handle, void *data, uint32_t size) {
  mock_ctx_t *ctx = hw_device_get_context(handle);
  if (ctx == NULL) {
    return HW_NULLPTR;
  }
  ctx->read_count++;
  if ((data != NULL) && (size != 0U)) {
    *(uint8_t *)data = ctx->value;
  }
  return ctx->result;
}

static hw_status_t mock_write(hw_handle_t handle, const void *data,
                              uint32_t size) {
  mock_ctx_t *ctx = hw_device_get_context(handle);
  if (ctx == NULL) {
    return HW_NULLPTR;
  }
  ctx->write_count++;
  if ((data != NULL) && (size != 0U)) {
    ctx->value = *(const uint8_t *)data;
  }
  return ctx->result;
}

static const hw_ops_t mock_ops = {.init = mock_init,
                                  .deinit = mock_deinit,
                                  .reset = mock_reset,
                                  .read = mock_read,
                                  .write = mock_write};

/* ------------------------------------------------------------------------- */
/* Helpers                                                                   */
/* ------------------------------------------------------------------------- */

static hw_handle_t register_mock(const char *name, mock_ctx_t *ctx) {
  const hw_device_config_t config = {
      .name = name, .ops = &mock_ops, .context = ctx};
  hw_handle_t handle = {0U, 0U};

  CHECK(hw_device_register(&config, &handle) == HW_OK);
  CHECK(handle.generation != 0U);
  return handle;
}

/** Every public operation must refuse @p handle. */
static void check_handle_rejected(hw_handle_t handle) {
  uint8_t byte = 0U;

  CHECK(hw_device_init(handle) == HW_INVALID_ARG);
  CHECK(hw_device_deinit(handle) == HW_INVALID_ARG);
  CHECK(hw_device_reset(handle) == HW_INVALID_ARG);
  CHECK(hw_device_read(handle, &byte, sizeof(byte)) == HW_INVALID_ARG);
  CHECK(hw_device_write(handle, &byte, sizeof(byte)) == HW_INVALID_ARG);
  CHECK(hw_device_unregister(handle) == HW_INVALID_ARG);
  CHECK(hw_device_get_name(handle) == NULL);
  CHECK(hw_device_get_context(handle) == NULL);
  CHECK(hw_device_get_state(handle) == HW_DEVICE_STATE_UNREGISTERED);
}

/* ------------------------------------------------------------------------- */
/* Tests                                                                     */
/* ------------------------------------------------------------------------- */

/** Each API call reaches the matching callback exactly once. */
static void test_lifecycle(void) {
  mock_ctx_t ctx = MOCK_CTX_INIT;
  const hw_handle_t dev = register_mock("mock_device", &ctx);
  const uint8_t tx = 0xA5U;
  uint8_t rx = 0U;

  CHECK(hw_device_get_name(dev) != NULL);
  CHECK(strcmp(hw_device_get_name(dev), "mock_device") == 0);
  CHECK(hw_device_get_context(dev) == &ctx);

  CHECK(hw_device_init(dev) == HW_OK);
  CHECK(ctx.init_count == 1U);

  CHECK(hw_device_reset(dev) == HW_OK);
  CHECK(ctx.reset_count == 1U);

  CHECK(hw_device_read(dev, &rx, sizeof(rx)) == HW_OK);
  CHECK(ctx.read_count == 1U);
  CHECK(rx == 0x42U);

  CHECK(hw_device_write(dev, &tx, sizeof(tx)) == HW_OK);
  CHECK(ctx.write_count == 1U);
  CHECK(ctx.value == tx);

  CHECK(hw_device_deinit(dev) == HW_OK);
  CHECK(ctx.deinit_count == 1U);

  CHECK(hw_device_unregister(dev) == HW_OK);
}

/** Bad arguments are refused before they reach memory or the driver. */
static void test_invalid_arguments(void) {
  mock_ctx_t ctx = MOCK_CTX_INIT;
  const hw_device_config_t config = {
      .name = "args", .ops = &mock_ops, .context = &ctx};
  const hw_device_config_t no_name = {.ops = &mock_ops};
  const hw_device_config_t no_ops = {.name = "no_ops"};
  const hw_handle_t poison = {.slot = 0xFFFFU, .generation = 0xFFFFU};
  hw_handle_t out = poison;
  uint8_t byte = 0U;

  CHECK(hw_device_register(NULL, &out) == HW_NULLPTR);
  CHECK(hw_device_register(&config, NULL) == HW_NULLPTR);
  CHECK(hw_device_register(NULL, NULL) == HW_NULLPTR);

  /* A rejected config must overwrite the caller's handle with an invalid one.
   */
  CHECK(hw_device_register(&no_name, &out) == HW_INVALID_ARG);
  CHECK((out.slot == 0U) && (out.generation == 0U));
  out = poison;
  CHECK(hw_device_register(&no_ops, &out) == HW_INVALID_ARG);
  CHECK((out.slot == 0U) && (out.generation == 0U));

  const hw_handle_t dev = register_mock("args", &ctx);

  /* Bad buffers are reported as such in both states. */
  for (int pass = 0; pass < 2; pass++) {
    CHECK(hw_device_read(dev, NULL, 1U) == HW_NULLPTR);
    CHECK(hw_device_write(dev, NULL, 1U) == HW_NULLPTR);
    CHECK(hw_device_write(dev, &byte, 0U) == HW_INVALID_ARG);

    if (pass == 0) {
      CHECK(hw_device_init(dev) == HW_OK);
    }
  }

  CHECK(ctx.read_count == 0U);
  CHECK(ctx.write_count == 0U);

  CHECK(hw_device_deinit(dev) == HW_OK);
  CHECK(hw_device_unregister(dev) == HW_OK);
}

/** A failed init returns the driver's status and stays REGISTERED. */
static void test_init_error_propagation(void) {
  mock_ctx_t ctx = MOCK_CTX_INIT;
  const hw_handle_t dev = register_mock("init_error", &ctx);

  ctx.result = HW_TIMEOUT;
  CHECK(hw_device_init(dev) == HW_TIMEOUT);
  CHECK(ctx.init_count == 1U);
  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_REGISTERED);

  CHECK(hw_device_unregister(dev) == HW_OK);
}

/** A failed deinit returns the driver's status and stays INITIALIZED. */
static void test_deinit_error_propagation(void) {
  mock_ctx_t ctx = MOCK_CTX_INIT;
  const hw_handle_t dev = register_mock("deinit_error", &ctx);

  CHECK(hw_device_init(dev) == HW_OK);

  ctx.result = HW_IOERR;
  CHECK(hw_device_deinit(dev) == HW_IOERR);
  CHECK(ctx.deinit_count == 1U);
  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_INITIALIZED);

  /* Clear the fault so the device can be cleaned up. */
  ctx.result = HW_OK;
  CHECK(hw_device_deinit(dev) == HW_OK);
  CHECK(hw_device_unregister(dev) == HW_OK);
}

/** reset/read/write return the driver's status. */
static void test_io_error_propagation(void) {
  mock_ctx_t ctx = MOCK_CTX_INIT;
  const hw_handle_t dev = register_mock("io_error", &ctx);
  uint8_t byte = 0U;

  CHECK(hw_device_init(dev) == HW_OK);

  ctx.result = HW_IOERR;
  CHECK(hw_device_reset(dev) == HW_IOERR);
  CHECK(hw_device_read(dev, &byte, sizeof(byte)) == HW_IOERR);
  CHECK(hw_device_write(dev, &byte, sizeof(byte)) == HW_IOERR);

  ctx.result = HW_OK;
  CHECK(hw_device_deinit(dev) == HW_OK);
  CHECK(hw_device_unregister(dev) == HW_OK);
}

/** Out-of-order calls are refused without reaching the driver. */
static void test_state_machine(void) {
  mock_ctx_t ctx = MOCK_CTX_INIT;
  const hw_handle_t dev = register_mock("fsm", &ctx);
  uint8_t byte = 0U;

  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_REGISTERED);
  CHECK(hw_device_deinit(dev) == HW_INVALID_STATE);
  CHECK(hw_device_reset(dev) == HW_INVALID_STATE);
  CHECK(hw_device_read(dev, &byte, sizeof(byte)) == HW_INVALID_STATE);
  CHECK(hw_device_write(dev, &byte, sizeof(byte)) == HW_INVALID_STATE);
  CHECK(ctx.deinit_count + ctx.reset_count == 0U);
  CHECK(ctx.read_count + ctx.write_count == 0U);

  CHECK(hw_device_init(dev) == HW_OK);
  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_INITIALIZED);
  CHECK(hw_device_init(dev) == HW_INVALID_STATE);
  CHECK(hw_device_unregister(dev) == HW_INVALID_STATE);
  CHECK(ctx.init_count == 1U);

  CHECK(hw_device_deinit(dev) == HW_OK);
  CHECK(hw_device_unregister(dev) == HW_OK);
}

/** Missing callbacks are reported, never called through a NULL pointer. */
static void test_unsupported_operations(void) {
  static const hw_ops_t empty_ops = {0};
  static const hw_ops_t init_only_ops = {.init = mock_init};
  mock_ctx_t ctx = MOCK_CTX_INIT;
  hw_device_config_t config = {
      .name = "partial", .ops = &empty_ops, .context = &ctx};
  hw_handle_t dev = {0U, 0U};
  uint8_t byte = 0U;

  /* No init: the device can never leave REGISTERED. */
  CHECK(hw_device_register(&config, &dev) == HW_OK);
  CHECK(hw_device_init(dev) == HW_NOT_SUPPORTED);
  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_REGISTERED);
  CHECK(hw_device_unregister(dev) == HW_OK);

  /* init only: every other operation is missing. */
  config.ops = &init_only_ops;
  CHECK(hw_device_register(&config, &dev) == HW_OK);
  CHECK(hw_device_init(dev) == HW_OK);

  CHECK(hw_device_reset(dev) == HW_NOT_SUPPORTED);
  CHECK(hw_device_read(dev, &byte, sizeof(byte)) == HW_NOT_SUPPORTED);
  CHECK(hw_device_write(dev, &byte, sizeof(byte)) == HW_NOT_SUPPORTED);
  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_INITIALIZED);

  /* A missing deinit is a no-op, not an error. */
  CHECK(hw_device_deinit(dev) == HW_OK);
  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_REGISTERED);
  CHECK(hw_device_unregister(dev) == HW_OK);
}

/** Two devices sharing one ops table keep separate state. */
static void test_context_isolation(void) {
  mock_ctx_t ctx_a = MOCK_CTX_INIT;
  mock_ctx_t ctx_b = MOCK_CTX_INIT;
  const hw_handle_t a = register_mock("a", &ctx_a);
  const hw_handle_t b = register_mock("b", &ctx_b);
  const uint8_t tx = 0x11U;

  CHECK(a.slot != b.slot);
  CHECK(hw_device_init(a) == HW_OK);
  CHECK(hw_device_write(a, &tx, sizeof(tx)) == HW_OK);

  CHECK(ctx_a.value == tx);
  CHECK(ctx_b.value == 0x42U);
  CHECK(ctx_b.init_count == 0U);
  CHECK(ctx_b.write_count == 0U);

  CHECK(hw_device_deinit(a) == HW_OK);
  CHECK(hw_device_unregister(a) == HW_OK);
  CHECK(hw_device_unregister(b) == HW_OK);
}

/** An old handle must not reach the new occupant of its slot. */
static void test_stale_handle(void) {
  mock_ctx_t old_ctx = MOCK_CTX_INIT;
  mock_ctx_t new_ctx = MOCK_CTX_INIT;

  const hw_handle_t old_dev = register_mock("old", &old_ctx);
  CHECK(hw_device_unregister(old_dev) == HW_OK);
  check_handle_rejected(old_dev); /* slot empty */

  const hw_handle_t new_dev = register_mock("new", &new_ctx);
  CHECK(new_dev.slot == old_dev.slot);
  CHECK(new_dev.generation != old_dev.generation);
  check_handle_rejected(old_dev); /* slot reoccupied */

  /* The rejected calls, unregister included, left the new device alone. */
  CHECK(new_ctx.init_count == 0U);
  CHECK(new_ctx.deinit_count == 0U);
  CHECK(new_ctx.reset_count == 0U);
  CHECK(new_ctx.read_count == 0U);
  CHECK(new_ctx.write_count == 0U);
  CHECK(hw_device_get_name(new_dev) != NULL);

  CHECK(hw_device_unregister(new_dev) == HW_OK);
}

/** Handles that were never issued, including an out-of-range slot. */
static void test_forged_handle(void) {
  const hw_handle_t zero = {0U, 0U};
  const hw_handle_t past_end = {.slot = HW_DEVICE_MAX_INSTANCES,
                                .generation = 1U};

  check_handle_rejected(zero);
  check_handle_rejected(past_end);
}

/** The pool holds exactly HW_DEVICE_MAX_INSTANCES and recovers when freed. */
static void test_pool_capacity(void) {
  mock_ctx_t ctx = MOCK_CTX_INIT;
  const hw_device_config_t config = {
      .name = "pool", .ops = &mock_ops, .context = &ctx};
  hw_handle_t handles[HW_DEVICE_MAX_INSTANCES];
  hw_handle_t extra = {0U, 0U};

  for (size_t i = 0U; i < HW_DEVICE_MAX_INSTANCES; i++) {
    handles[i] = register_mock("pool", &ctx);
    for (size_t j = 0U; j < i; j++) {
      CHECK(handles[i].slot != handles[j].slot);
    }
  }

  CHECK(hw_device_register(&config, &extra) == HW_NO_MEMORY);

  /* Free one from the middle: exactly that slot must come back. */
  const size_t victim = HW_DEVICE_MAX_INSTANCES / 2U;
  const hw_handle_t stale = handles[victim];
  CHECK(hw_device_unregister(stale) == HW_OK);
  handles[victim] = register_mock("pool", &ctx);
  CHECK(handles[victim].slot == stale.slot);
  CHECK(handles[victim].generation != stale.generation);
  CHECK(hw_device_register(&config, &extra) == HW_NO_MEMORY);

  for (size_t i = 0U; i < HW_DEVICE_MAX_INSTANCES; i++) {
    CHECK(hw_device_unregister(handles[i]) == HW_OK);
  }
}

/** An initialized device must be deinitialized before it can be unregistered.
 */
static void test_unregister_initialized_device(void) {
  mock_ctx_t ctx = MOCK_CTX_INIT;
  const hw_handle_t dev = register_mock("busy", &ctx);

  CHECK(hw_device_init(dev) == HW_OK);
  CHECK(hw_device_unregister(dev) == HW_INVALID_STATE);

  /* The refusal left the device intact, and did not deinit it implicitly. */
  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_INITIALIZED);
  CHECK(hw_device_get_context(dev) == &ctx);
  CHECK(ctx.deinit_count == 0U);

  CHECK(hw_device_deinit(dev) == HW_OK);
  CHECK(ctx.deinit_count == 1U);
  CHECK(hw_device_unregister(dev) == HW_OK);
  CHECK(hw_device_get_state(dev) == HW_DEVICE_STATE_UNREGISTERED);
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
  printf("HW Device Framework Tests\n-------------------------\n");

  RUN(test_lifecycle);
  RUN(test_invalid_arguments);
  RUN(test_init_error_propagation);
  RUN(test_deinit_error_propagation);
  RUN(test_io_error_propagation);
  RUN(test_state_machine);
  RUN(test_unregister_initialized_device);
  RUN(test_unsupported_operations);
  RUN(test_context_isolation);
  RUN(test_stale_handle);
  RUN(test_forged_handle);
  RUN(test_pool_capacity);

  printf("-------------------------\nAll tests passed.\n");
  return EXIT_SUCCESS;
}
