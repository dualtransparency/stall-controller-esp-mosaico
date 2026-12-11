#include "stall.h"
#include "bosch/bme280.h"
#include "esp_rom_sys.h"
#include <math.h>

/* Fixed, conflict-free wiring profile documented in docs/hardware.md. */
static uint8_t bme_addr = 0x76;
static const uint8_t ens_addr = 0x53, ccs_addr = 0x5b;
static bool bme_ready;
static enum { GAS_UNKNOWN, GAS_ENS, GAS_CCS } gas;
static uint64_t gas_started;
#define CONDITION_MS (30u * 60u * 1000u)

static int8_t bosch_read(uint8_t reg, uint8_t *p, uint32_t n, void *addr)
{
    return reg_read(*(uint8_t *)addr, reg, p, n) ? 0 : -1;
}

static int8_t bosch_write(uint8_t reg, const uint8_t *p, uint32_t n, void *addr)
{
    return reg_write(*(uint8_t *)addr, reg, p, n) ? 0 : -1;
}

static void delay_us(uint32_t us, void *ctx)
{
    (void)ctx;
    esp_rom_delay_us(us);
}

static struct bme280_dev bme = {
    .intf = BME280_I2C_INTF, .intf_ptr = &bme_addr, .read = bosch_read,
    .write = bosch_write, .delay_us = delay_us,
};

static void sample_bme(sample_t *s)
{
    if (!bme_ready) {
        uint8_t id;
        if (!reg_read(bme_addr, 0xd0, &id, 1)) return;
        if (id != BME280_CHIP_ID) { s->bme_status = "wrong_id"; return; }
        const struct bme280_settings settings = {
            .osr_t = BME280_OVERSAMPLING_1X, .osr_p = BME280_OVERSAMPLING_1X,
            .osr_h = BME280_OVERSAMPLING_1X, .standby_time = BME280_STANDBY_TIME_500_MS
        };
        bme_ready = bme280_init(&bme) == BME280_OK &&
            bme280_set_sensor_settings(BME280_SEL_ALL_SETTINGS, &settings, &bme) == BME280_OK &&
            bme280_set_sensor_mode(BME280_POWERMODE_NORMAL, &bme) == BME280_OK;
        s->bme_status = bme_ready ? "starting" : "io_error";
        return;
    }
    struct bme280_data data;
    uint8_t mode;
    if (bme280_get_sensor_mode(&mode, &bme) != BME280_OK || mode != BME280_POWERMODE_NORMAL ||
        bme280_get_sensor_data(BME280_ALL, &data, &bme) != BME280_OK) {
        bme_ready = false;
        s->bme_status = "io_error";
        return;
    }
    s->temp_c = data.temperature;
    s->rh_pct = data.humidity;
    s->pressure_hpa = data.pressure / 100.0;
    s->bme_status = "ok";
}

/* STATUS.ERROR is latched until ERROR_ID is read. Clear it after reporting
 * the failed sample so the next polling cycle can initialize the chip again. */
static bool ccs_status_ok(uint8_t status)
{
    if (!(status & 1)) return true;
    uint8_t error_id;
    (void)reg_read(ccs_addr, 0xe0, &error_id, 1);
    return false;
}

static bool gas_init(sample_t *s)
{
    uint8_t id[2], stat;
    if (reg_read(ens_addr, 0, id, 2) && id[0] == 0x60 && id[1] == 0x01) {
        s->gas_model = "ENS160";
        uint8_t standard = 2;
        if (!reg_write(ens_addr, 0x10, &standard, 1)) return false;
        gas = GAS_ENS;
    } else if (reg_read(ccs_addr, 0x20, id, 1) && id[0] == 0x81) {
        s->gas_model = "CCS811";
        if (!reg_read(ccs_addr, 0, &stat, 1) || !ccs_status_ok(stat) || !(stat & 0x10)) return false;
        if (!(stat & 0x80)) {
            if (!reg_write(ccs_addr, 0xf4, NULL, 0)) return false;
            esp_rom_delay_us(2000);
        }
        uint8_t mode = 0x10;
        if (!reg_write(ccs_addr, 1, &mode, 1)) return false;
        gas = GAS_CCS;
    } else {
        return true;  /* Neither supported ID answered. Leave missing in this row. */
    }
    gas_started = s->ms;
    s->gas_status = "warming";
    return true;
}

static bool compensate(const sample_t *s)
{
    if (!isfinite(s->temp_c) || !isfinite(s->rh_pct)) return true;
    uint16_t rh = (uint16_t)lround(s->rh_pct * 512);
    if (gas == GAS_ENS) {
        uint16_t t = (uint16_t)lround((s->temp_c + 273.15) * 64);
        uint8_t p[] = { (uint8_t)t, (uint8_t)(t >> 8), (uint8_t)rh, (uint8_t)(rh >> 8) };
        return reg_write(ens_addr, 0x13, p, sizeof(p));
    }
    if (s->temp_c < -25) return true;
    uint16_t t = (uint16_t)lround((s->temp_c + 25) * 512);
    uint8_t p[] = { (uint8_t)(rh >> 8), (uint8_t)rh, (uint8_t)(t >> 8), (uint8_t)t };
    return reg_write(ccs_addr, 5, p, sizeof(p));
}

static bool sample_gas(sample_t *s)
{
    if (gas == GAS_UNKNOWN) return gas_init(s);
    s->gas_model = gas == GAS_ENS ? "ENS160" : "CCS811";
    if (!compensate(s)) return false;
    uint8_t status, raw[8];
    int eco2, tvoc;
    if (gas == GAS_ENS) {
        if (!reg_read(ens_addr, 0x20, &status, 1)) return false;
        if (status & 0x40) return false;
        if (!(status & 0x80)) {
            /* OPMODE takes effect asynchronously. Reissuing STANDARD each
             * poll would restart conditioning on a slow-to-start sensor. */
            uint8_t mode;
            if (!reg_read(ens_addr, 0x10, &mode, 1) || mode != 2) return false;
            s->gas_status = "waiting";
            return true;
        }
        unsigned validity = (status >> 2) & 3;
        if (validity == 3) { s->gas_status = "invalid"; return true; }
        if (validity != 0) { s->gas_status = "warming"; return true; }
        if (!(status & 2)) { s->gas_status = "waiting"; return true; }
        if (!reg_read(ens_addr, 0x21, raw, 5)) return false;
        tvoc = raw[1] | (raw[2] << 8);
        eco2 = raw[3] | (raw[4] << 8);
    } else {
        if (!reg_read(ccs_addr, 0, &status, 1) || !ccs_status_ok(status) || !(status & 0x80)) return false;
        if (!(status & 8)) { s->gas_status = "waiting"; return true; }
        if (!reg_read(ccs_addr, 2, raw, sizeof(raw)) || !ccs_status_ok(raw[4])) return false;
        eco2 = (raw[0] << 8) | raw[1];
        tvoc = (raw[2] << 8) | raw[3];
    }
    if (s->ms - gas_started < CONDITION_MS) {
        s->gas_status = "warming";
    } else if (eco2 < 400) {
        s->gas_status = "invalid";
    } else {
        s->eco2_ppm = eco2;
        s->tvoc_ppb = tvoc;
        s->gas_status = "ok";
    }
    return true;
}

void env_sample(sample_t *s)
{
    sample_bme(s);
    if (!sample_gas(s)) {
        gas = GAS_UNKNOWN;
        s->gas_status = "io_error";
    }
}
