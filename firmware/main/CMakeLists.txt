idf_component_register(
    SRCS "controller.c" "bus.c" "environment.c" "mics.c" "dust.c"
         "record.c" "session.c" "bosch/bme280.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES esp-mosaico-bsp mosaico_nand_storage esp_mosaico_app_recovery esp_iris
                  nvs_flash esp_timer esp_adc esp_driver_ledc esp_driver_gpio esp_driver_i2c
                  esp_hw_support esp_rom vfs lvgl)
