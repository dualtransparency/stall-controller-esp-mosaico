#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t ms;
    unsigned seq;
    const char *bme_status, *gas_model, *gas_status, *mics_status, *dust_status;
    double temp_c, rh_pct, pressure_hpa, nh3_est_ppm, co_est_ppm, ch4_est_ppm;
    int eco2_ppm, tvoc_ppb, ox_raw, red_raw, power_raw, dust_adc, dust_mv;
} sample_t;

/* 7-bit address. 0-length write sends the command byte alone (CCS811 APP_START). */
bool reg_read(uint8_t addr, uint8_t reg, uint8_t *data, size_t n);
bool reg_write(uint8_t addr, uint8_t reg, const uint8_t *data, size_t n);
void mics_sample(sample_t *out);
void dust_sample(sample_t *out);
void env_sample(sample_t *out);
void sample_clear(sample_t *out, unsigned seq, uint64_t ms);
int sample_json(const sample_t *s, char *buf, size_t n);
