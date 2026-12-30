# hw_device

A small C11 framework for registering hardware drivers in a static pool and
driving them through one lifecycle. No heap allocation.

## Layout

| File | Contents |
|---|---|
| `include/hw_device.h` | Public API, states, config, pool size |
| `include/hw_handle.h` | `hw_handle_t` |
| `include/hw_ops.h` | Driver operations table |
| `include/hw_status.h` | Status codes |
| `src/hw_device.c` | Implementation |
| `src/hw_device_internal.h` | Pool entry layout (private) |

Paths are relative to `components/hw_device/`.

## Lifecycle

```text
UNREGISTERED --register--> REGISTERED --init----> INITIALIZED
UNREGISTERED <-unregister- REGISTERED <-deinit--- INITIALIZED
```

`reset`, `read` and `write` require `INITIALIZED` and do not change the state.

## Example

```c
#include <stdio.h>

#include "hw_device.h"

static hw_status_t led_init(hw_handle_t handle) {
  (void)handle;
  return HW_OK;
}

static hw_status_t led_write(hw_handle_t handle, const void *data,
                             uint32_t size) {
  uint8_t *level = hw_device_get_context(handle);
  (void)size;
  *level = *(const uint8_t *)data;
  return HW_OK;
}

static const hw_ops_t led_ops = {.init = led_init, .write = led_write};

int main(void) {
  static uint8_t level;
  const hw_device_config_t config = {
      .name = "led", .ops = &led_ops, .context = &level};
  const uint8_t on = 1U;
  hw_handle_t led;

  if (hw_device_register(&config, &led) != HW_OK) {
    return 1;
  }

  if (hw_device_init(led) == HW_OK) {
    if (hw_device_write(led, &on, sizeof(on)) == HW_OK) {
      printf("%s = %u\n", hw_device_get_name(led), (unsigned)level);
    }
    (void)hw_device_deinit(led);
  }

  return (hw_device_unregister(led) == HW_OK) ? 0 : 1;
}
```

## API

"Bad handle" means zeroed, out of range, unregistered or stale. It yields
`HW_INVALID_ARG`. A call in the wrong state yields `HW_INVALID_STATE`.

| Function | Needs state | Other results |
|---|---|---|
| `hw_device_register` | free slot | `HW_NULLPTR`: `config` or `handle` is `NULL`. `HW_INVALID_ARG`: `name` or `ops` is `NULL`. `HW_NO_MEMORY`: pool full |
| `hw_device_init` | `REGISTERED` | `HW_NOT_SUPPORTED` if no callback, else the driver's status |
| `hw_device_deinit` | `INITIALIZED` | `HW_OK` if no callback, else the driver's status |
| `hw_device_unregister` | `REGISTERED` | |
| `hw_device_reset` | `INITIALIZED` | `HW_NOT_SUPPORTED` or the driver's status |
| `hw_device_read` / `write` | `INITIALIZED` | `HW_INVALID_ARG`: `data` is `NULL` or `size` is 0. `HW_NOT_SUPPORTED` or the driver's status |
| `hw_device_get_context` | any | `NULL` on a bad handle |
| `hw_device_get_name` | any | `NULL` on a bad handle |
| `hw_device_get_state` | any | `UNREGISTERED` on a bad handle |

A failed `init` or `deinit` leaves the state unchanged.

## Writing a driver

- Set only the callbacks you support. A driver with no `init` can be
  registered but never used.
- Get per-device data with `hw_device_get_context(handle)`.
- Return `HW_OK` on success. Other codes reach the caller unchanged.
- `read` and `write` report no transferred count: treat `size` as all or
  nothing.

## Constraints

- **Not thread-safe or ISR-safe.** Serialize access externally.
- Callbacks must not call `init`, `deinit` or `unregister` on their own
  handle.
- `name`, `ops` and `context` are stored as pointers and must stay valid until
  `unregister`.
- Treat `hw_handle_t` fields as private.
- `HW_DEVICE_STATE_ERROR` is declared but never set.

## Configuration

`HW_DEVICE_MAX_INSTANCES` defaults to 8. It must be between 1 and 65535.
Override it for **every** file in the build:
`-DHW_DEVICE_MAX_INSTANCES=16`.

## Tests

From the project root:

```bash
source export.sh && compile_tests
```
