#pragma once
#include "esp_iris.h"

typedef struct mosaico_nand_storage_config mosaico_nand_storage_config_t;
esp_err_t mosaico_nand_storage_mount(const mosaico_nand_storage_config_t *config);
