#include "stall.h"
#include "bsp/subboard.h"
#include <string.h>

static i2c_master_dev_handle_t dev[128];
static i2c_master_dev_handle_t device(uint8_t addr)
{
    i2c_master_bus_handle_t bus = bsp_subboard_get_i2c_bus();
    if (!bus || addr >= 128) return NULL;
    if (!dev[addr]) {
        i2c_device_config_t cfg = { .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = addr, .scl_speed_hz = 100000, .scl_wait_us = 20000 };
        if (i2c_master_bus_add_device(bus, &cfg, &dev[addr]) != ESP_OK) return NULL;
    }
    return dev[addr];
}

bool reg_read(uint8_t addr, uint8_t reg, uint8_t *data, size_t n)
{
    i2c_master_dev_handle_t handle = device(addr);
    return handle && i2c_master_transmit_receive(handle, &reg, 1, data, n, 60) == ESP_OK;
}

bool reg_write(uint8_t addr, uint8_t reg, const uint8_t *data, size_t n)
{
    uint8_t packet[32] = {reg};
    if (n > sizeof(packet) - 1) return false;
    if (n) memcpy(packet + 1, data, n);
    i2c_master_dev_handle_t handle = device(addr);
    return handle && i2c_master_transmit(handle, packet, n + 1, 60) == ESP_OK;
}
