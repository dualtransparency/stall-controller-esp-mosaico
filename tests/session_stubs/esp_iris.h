#pragma once
#include <assert.h>
#include <stdint.h>

typedef int esp_err_t;
enum {
    ESP_OK = 0,
    ESP_FAIL = -1,
    ESP_ERR_INVALID_STATE = 0x103,
    ESP_IRIS_FILE_VOLUME_READ = 1,
    ESP_IRIS_FILE_VOLUME_LIST = 2,
};
#define ESP_ERROR_CHECK_WITHOUT_ABORT(call) assert((call) == ESP_OK)

typedef struct {
    const char *id;
    const char *base_path;
    uint32_t capabilities;
} esp_iris_file_volume_config_t;

esp_err_t esp_iris_file_volume_register_deferred(
    const esp_iris_file_volume_config_t *config, esp_err_t (*status)(void *), void *ctx);
