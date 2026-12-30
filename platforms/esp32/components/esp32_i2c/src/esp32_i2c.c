#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "esp_err.h"
#include "esp_log.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "driver/i2c_master.h"

#include "esp32_i2c.h"

#include "hw_i2c.h"
#include "hw_ops.h"

#define ESP32_I2C_DEVICE_COUNT 128

static const char *TAG = "esp32_i2c";

typedef struct {
  hw_handle_t device;

  hw_interface_t interface;

  esp32_i2c_config_t config;

  i2c_master_bus_handle_t bus;
  i2c_master_dev_handle_t devices[ESP32_I2C_DEVICE_COUNT];

  SemaphoreHandle_t mutex;

  bool initialized;
} esp32_i2c_t;

/* ---------------------------------------------------------
 * Error mapping
 * --------------------------------------------------------- */

static hw_status_t esp32_i2c_map_error(esp_err_t error) {
  switch (error) {
  case ESP_OK:
    return HW_OK;

  case ESP_ERR_INVALID_ARG:
    return HW_INVALID_ARG;

  case ESP_ERR_NO_MEM:
    return HW_NO_MEMORY;

  case ESP_ERR_TIMEOUT:
    return HW_TIMEOUT;

  case ESP_ERR_INVALID_STATE:
    return HW_INVALID_STATE;

  default:
    return HW_IOERR;
  }
}

/* ---------------------------------------------------------
 * Device lookup
 * --------------------------------------------------------- */

static hw_status_t esp32_i2c_get_device(esp32_i2c_t *i2c, uint8_t address,
                                        i2c_master_dev_handle_t *device) {
  if (i2c == NULL || device == NULL) {
    return HW_NULLPTR;
  }

  if (address > 0x7F) {
    return HW_INVALID_ARG;
  }

  if (!i2c->initialized || i2c->bus == NULL) {
    return HW_NOT_INITIALIZED;
  }

  if (i2c->devices[address] == NULL) {
    const i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = i2c->config.clock_speed_hz,
    };

    esp_err_t error =
        i2c_master_bus_add_device(i2c->bus, &config, &i2c->devices[address]);

    if (error != ESP_OK) {
      return esp32_i2c_map_error(error);
    }
  }

  *device = i2c->devices[address];

  return HW_OK;
}

/* ---------------------------------------------------------
 * Hardware device lifecycle
 * --------------------------------------------------------- */

static hw_status_t esp32_i2c_init(hw_handle_t handle) {
  esp32_i2c_t *i2c = hw_device_get_context(handle);

  if (i2c == NULL) {
    return HW_NULLPTR;
  }

  if (i2c->initialized) {
    return HW_ALREADY_INITIALIZED;
  }

  i2c->mutex = xSemaphoreCreateMutex();

  if (i2c->mutex == NULL) {
    return HW_NO_MEMORY;
  }

  const i2c_master_bus_config_t config = {
      .i2c_port = i2c->config.port,
      .sda_io_num = i2c->config.sda_pin,
      .scl_io_num = i2c->config.scl_pin,
      .clk_source = I2C_CLK_SRC_DEFAULT,
      .glitch_ignore_cnt = i2c->config.glitch_ignore_cnt,
      .intr_priority = 0,
      .trans_queue_depth = 0,
      .flags.enable_internal_pullup = i2c->config.enable_internal_pullup,
      .flags.allow_pd = 0,
  };

  esp_err_t error = i2c_new_master_bus(&config, &i2c->bus);

  if (error != ESP_OK) {
    vSemaphoreDelete(i2c->mutex);
    i2c->mutex = NULL;

    return esp32_i2c_map_error(error);
  }

  i2c->initialized = true;

  ESP_LOGI(TAG, "I2C bus initialized: port=%d SDA=%d SCL=%d speed=%lu",
           (int)i2c->config.port, (int)i2c->config.sda_pin,
           (int)i2c->config.scl_pin, (unsigned long)i2c->config.clock_speed_hz);

  return HW_OK;
}

static hw_status_t esp32_i2c_deinit(hw_handle_t handle) {
  esp32_i2c_t *i2c = hw_device_get_context(handle);

  if (i2c == NULL) {
    return HW_NULLPTR;
  }

  if (!i2c->initialized) {
    return HW_NOT_INITIALIZED;
  }

  xSemaphoreTake(i2c->mutex, portMAX_DELAY);

  /*
   * Remove all cached device handles before deleting
   * the master bus.
   */
  for (uint16_t address = 0; address < ESP32_I2C_DEVICE_COUNT; address++) {
    if (i2c->devices[address] == NULL) {
      continue;
    }

    esp_err_t error = i2c_master_bus_rm_device(i2c->devices[address]);

    if (error != ESP_OK) {
      xSemaphoreGive(i2c->mutex);
      return esp32_i2c_map_error(error);
    }

    i2c->devices[address] = NULL;
  }

  esp_err_t error = i2c_del_master_bus(i2c->bus);

  if (error != ESP_OK) {
    xSemaphoreGive(i2c->mutex);
    return esp32_i2c_map_error(error);
  }

  i2c->bus = NULL;
  i2c->initialized = false;

  xSemaphoreGive(i2c->mutex);

  vSemaphoreDelete(i2c->mutex);
  i2c->mutex = NULL;

  ESP_LOGI(TAG, "I2C bus deinitialized");

  return HW_OK;
}

/* ---------------------------------------------------------
 * Generic I2C interface operations
 * --------------------------------------------------------- */

static hw_status_t esp32_i2c_write(void *context, uint8_t address,
                                   const uint8_t *data, uint16_t size) {
  esp32_i2c_t *i2c = context;

  if (i2c == NULL || data == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0 || address > 0x7F) {
    return HW_INVALID_ARG;
  }

  if (!i2c->initialized || i2c->mutex == NULL) {
    return HW_NOT_INITIALIZED;
  }

  xSemaphoreTake(i2c->mutex, portMAX_DELAY);

  i2c_master_dev_handle_t device;

  hw_status_t status = esp32_i2c_get_device(i2c, address, &device);

  if (status == HW_OK) {
    esp_err_t error =
        i2c_master_transmit(device, data, size, (int)i2c->config.timeout_ms);

    status = esp32_i2c_map_error(error);
  }

  xSemaphoreGive(i2c->mutex);

  return status;
}

static hw_status_t esp32_i2c_read(void *context, uint8_t address, uint8_t *data,
                                  uint16_t size) {
  esp32_i2c_t *i2c = context;

  if (i2c == NULL || data == NULL) {
    return HW_NULLPTR;
  }

  if (size == 0 || address > 0x7F) {
    return HW_INVALID_ARG;
  }

  if (!i2c->initialized || i2c->mutex == NULL) {
    return HW_NOT_INITIALIZED;
  }

  xSemaphoreTake(i2c->mutex, portMAX_DELAY);

  i2c_master_dev_handle_t device;

  hw_status_t status = esp32_i2c_get_device(i2c, address, &device);

  if (status == HW_OK) {
    esp_err_t error =
        i2c_master_receive(device, data, size, (int)i2c->config.timeout_ms);

    status = esp32_i2c_map_error(error);
  }

  xSemaphoreGive(i2c->mutex);

  return status;
}

static hw_status_t esp32_i2c_write_read(void *context, uint8_t address,
                                        const uint8_t *write_data,
                                        uint16_t write_size, uint8_t *read_data,
                                        uint16_t read_size) {
  esp32_i2c_t *i2c = context;

  if (i2c == NULL || write_data == NULL || read_data == NULL) {
    return HW_NULLPTR;
  }

  if (write_size == 0 || read_size == 0 || address > 0x7F) {
    return HW_INVALID_ARG;
  }

  if (!i2c->initialized || i2c->mutex == NULL) {
    return HW_NOT_INITIALIZED;
  }

  xSemaphoreTake(i2c->mutex, portMAX_DELAY);

  i2c_master_dev_handle_t device;

  hw_status_t status = esp32_i2c_get_device(i2c, address, &device);

  if (status == HW_OK) {
    esp_err_t error =
        i2c_master_transmit_receive(device, write_data, write_size, read_data,
                                    read_size, (int)i2c->config.timeout_ms);

    status = esp32_i2c_map_error(error);
  }

  xSemaphoreGive(i2c->mutex);

  return status;
}

/* ---------------------------------------------------------
 * Operations tables
 * --------------------------------------------------------- */

static const hw_ops_t device_ops = {
    .init = esp32_i2c_init,
    .deinit = esp32_i2c_deinit,
};

static const hw_i2c_ops_t interface_ops = {
    .write = esp32_i2c_write,
    .read = esp32_i2c_read,
    .write_read = esp32_i2c_write_read,
};

static hw_status_t esp32_i2c_validate_config(const esp32_i2c_config_t *config) {
  if (config == NULL) {
    return HW_NULLPTR;
  }

  // SDA and SCL may not share the same GPIO pin.
  if (config->sda_pin == config->scl_pin) {
    return HW_INVALID_ARG;
  }

  // SDA and SCL may not use GPIO pins that represent values less than zero.
  if (config->sda_pin < 0 || config->scl_pin < 0) {
    return HW_INVALID_ARG;
  }

  // SDA and SCL may not exceed the maximum number of GPIO pins defined by the
  // SOC_GPIO_PIN_COUNT
  if (config->sda_pin >= SOC_GPIO_PIN_COUNT ||
      config->scl_pin >= SOC_GPIO_PIN_COUNT) {
    return HW_INVALID_ARG;
  }

  // I2C requires suitable clock speed aswell as a suitable timeout range
  if (config->clock_speed_hz == 0 || config->timeout_ms == 0 ||
      config->timeout_ms > INT_MAX) {
    return HW_INVALID_ARG;
  }

  return HW_OK;
}

/* ---------------------------------------------------------
 * Public API
 * --------------------------------------------------------- */

hw_status_t esp32_i2c_register(const esp32_i2c_config_t *config,
                               hw_handle_t *handle) {
  if (handle == NULL) {
    return HW_NULLPTR;
  }

  hw_status_t status = esp32_i2c_validate_config(config);

  if (status != HW_OK) {
    return status;
  }

  esp32_i2c_t *i2c = calloc(1, sizeof(*i2c));

  if (i2c == NULL) {
    return HW_NO_MEMORY;
  }

  i2c->config = *config;

  i2c->interface.type = HW_INTERFACE_TYPE_I2C;
  i2c->interface.ops = &interface_ops;
  i2c->interface.context = i2c;

  const hw_device_config_t device_config = {
      .name = "esp32_i2c",
      .ops = &device_ops,
      .context = i2c,
  };

  status = hw_device_register(&device_config, &i2c->device);

  if (status != HW_OK) {
    free(i2c);
    return status;
  }

  status = hw_device_init(i2c->device);

  if (status != HW_OK) {
    hw_device_unregister(i2c->device);
    free(i2c);
    return status;
  }

  *handle = i2c->device;

  return HW_OK;
}

hw_status_t esp32_i2c_unregister(hw_handle_t handle) {
  esp32_i2c_t *i2c = hw_device_get_context(handle);

  if (i2c == NULL) {
    return HW_INVALID_ARG;
  }

  hw_status_t status = hw_device_deinit(handle);

  if (status != HW_OK) {
    return status;
  }

  status = hw_device_unregister(handle);

  if (status != HW_OK) {
    return status;
  }

  free(i2c);

  return HW_OK;
}

hw_interface_handle_t esp32_i2c_get_interface(hw_handle_t handle) {
  esp32_i2c_t *i2c = hw_device_get_context(handle);

  if (i2c == NULL || !i2c->initialized) {
    return NULL;
  }

  return &i2c->interface;
}
