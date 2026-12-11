/* Register-level fixtures for SEN0335 v1 and v2. The actual Bosch SensorAPI,
 * environmental driver and sample initializer are linked into this executable. */
#include "stall.h"
#include "esp_rom_sys.h"

#include <assert.h>
#include <math.h>
#include <string.h>

static bool bme_present, ccs_present, ens_present;
static uint8_t bme_reg[256], ens_reg[256];
static uint8_t ccs_id, ccs_status, ccs_mode, ccs_frame[8], ccs_comp[4];
static unsigned app_starts;

void esp_rom_delay_us(uint32_t us)
{
    (void)us;
}

bool reg_read(uint8_t addr, uint8_t reg, uint8_t *p, size_t n)
{
    assert((size_t)reg + n <= 256);
    if (addr == 0x76 && bme_present) {
        memcpy(p, &bme_reg[reg], n);
        return true;
    }
    if (addr == 0x53 && ens_present) {
        memcpy(p, &ens_reg[reg], n);
        if (reg == 0x21) ens_reg[0x20] &= ~2; /* DATA_x clears NEWDAT */
        return true;
    }
    if (addr != 0x5b || !ccs_present) return false;
    if (reg == 0x02) {
        assert(n == 8);
        memcpy(p, ccs_frame, n);
        ccs_status &= ~8;
        return true;
    }
    assert(n == 1);
    switch (reg) {
        case 0x20: *p = ccs_id; break;
        case 0x00: *p = ccs_status; break;
        case 0xe0: *p = 2; ccs_status &= ~1; break;
        default: assert(0);
    }
    return true;
}

bool reg_write(uint8_t addr, uint8_t reg, const uint8_t *p, size_t n)
{
    if (addr == 0x76 && bme_present) {
        if (reg == 0xe0) {
            assert(n == 1 && *p == 0xb6);
            memset(&bme_reg[0xf2], 0, 4); /* Reset configuration and mode. */
        } else {
            assert(n && n % 2 == 1); /* Bosch burst writes interleave addresses. */
            bme_reg[reg] = p[0];
            for (size_t i = 1; i < n; i += 2) bme_reg[p[i]] = p[i+1];
        }
        return true;
    }
    if (addr == 0x53 && ens_present) {
        assert((size_t)reg + n <= sizeof(ens_reg));
        memcpy(&ens_reg[reg], p, n);
        return true;
    }
    if (addr != 0x5b || !ccs_present) return false;
    switch (reg) {
        case 0xf4:
            assert(n == 0 && !(ccs_status & 0x80));
            ++app_starts;
            ccs_status |= 0x80;
            break;
        case 1: assert(n == 1); ccs_mode = *p; break;
        case 5: assert(n == 4); memcpy(ccs_comp, p, n); break;
        default: assert(0);
    }
    return true;
}

static void configure_bme(void)
{
    /* Bosch's standard compensation example for temperature and pressure.
     * H2=256 and all other humidity trims zero make 12800 counts exactly 50%. */
    const int trims[] = {27504, 26435, -1000, 36477, -10685, 3024,
                         2855, 140, -7, 15500, -14600, 6000};
    for (size_t i = 0; i < sizeof(trims)/sizeof(trims[0]); ++i) {
        uint16_t word = (uint16_t)trims[i];
        bme_reg[0x88 + 2*i] = (uint8_t)word;
        bme_reg[0x89 + 2*i] = (uint8_t)(word >> 8);
    }
    bme_reg[0xd0] = 0x60;
    bme_reg[0xe2] = 1;
    const uint8_t data[] = {0x65, 0x5a, 0xc0, 0x7e, 0xed, 0x00, 0x32, 0x00};
    memcpy(&bme_reg[0xf7], data, sizeof(data)); /* P=415148, T=519888 */
}

static sample_t measure(uint64_t ms, const char *bme, const char *gas)
{
    sample_t s;
    sample_clear(&s, 1, ms);
    env_sample(&s);
    assert(strcmp(s.bme_status, bme) == 0);
    assert(strcmp(s.gas_status, gas) == 0);
    if (strcmp(bme, "ok") == 0) {
        assert(fabs(s.temp_c - 25.08) < 0.01);
        assert(fabs(s.pressure_hpa - 1006.53) < 0.02);
        assert(fabs(s.rh_pct - 50.0) < 1e-6);
    } else {
        assert(isnan(s.temp_c) && isnan(s.rh_pct) && isnan(s.pressure_hpa));
    }
    if (strcmp(gas, "ok") != 0) assert(s.eco2_ppm == -1 && s.tvoc_ppb == -1);
    return s;
}

int main(void)
{
    const unsigned settle = 1800000;
    measure(0, "missing", "missing");
    bme_present = ccs_present = ens_present = true;
    measure(1000, "wrong_id", "missing"); /* All three addresses ACK, wrong IDs. */
    configure_bme();
    ccs_id = 0x81;
    ccs_status = 0x10; /* APP_VALID, boot mode */
    sample_t s = measure(2000, "starting", "warming");
    assert(strcmp(s.gas_model, "CCS811") == 0 && app_starts == 1 && ccs_mode == 0x10);
    /* CCS811 results and compensation inputs are big-endian. */
    const uint8_t ccs_data[] = {0x06, 0x54, 0x01, 0x23, 0x98, 0, 0, 0};
    memcpy(ccs_frame, ccs_data, sizeof(ccs_data));
    ccs_status |= 8;
    measure(2000 + settle - 1, "ok", "warming");
    ccs_status |= 8;
    s = measure(2000 + settle, "ok", "ok");
    assert(s.eco2_ppm == 1620 && s.tvoc_ppb == 291);
    uint16_t temp_ccs = (uint16_t)lround((s.temp_c + 25) * 512);
    assert(ccs_comp[0] == 100 && ccs_comp[1] == 0);
    assert(ccs_comp[2] * 256 + ccs_comp[3] == temp_ccs);
    measure(3000 + settle, "ok", "waiting"); /* Reading result consumed DATA_READY. */
    ccs_status |= 1;  /* An I2C fault stays latched until ERROR_ID is read. */
    measure(3100 + settle, "ok", "io_error");
    assert(!(ccs_status & 1));
    ccs_status |= 1;
    measure(3200 + settle, "ok", "io_error"); /* Fault during re-init. */
    assert(!(ccs_status & 1));
    measure(3300 + settle, "ok", "warming");
    assert(app_starts == 1); /* Already in application mode. */
    ccs_status |= 8;
    ccs_frame[4] |= 1; /* Fault reported by ALG_RESULT_DATA after status poll. */
    measure(3400 + settle, "ok", "io_error");
    measure(3500 + settle, "ok", "warming");
    bme_present = ccs_present = false;
    measure(4000 + settle, "io_error", "io_error");
    measure(5000 + settle, "missing", "missing");

    /* Reconnect a different revision: validate ID and restart conditioning. */
    bme_present = true;
    ens_reg[0] = 0x60;
    ens_reg[1] = 0x01;
    unsigned restart = settle + 6000;
    s = measure(restart, "starting", "warming");
    assert(strcmp(s.gas_model, "ENS160") == 0 && ens_reg[0x10] == 2);
    const uint8_t ens_data[] = {2, 0x34, 0x02, 0x67, 0x05};
    memcpy(&ens_reg[0x21], ens_data, sizeof(ens_data));
    ens_reg[0x20] = 0; /* Mode selected, engine still starting. */
    measure(restart + 1000, "ok", "waiting");
    ens_reg[0x20] = 0x82;
    measure(restart + settle - 1, "ok", "warming");
    ens_reg[0x20] = 0x86; /* On-chip warm-up outranks elapsed host time. */
    measure(restart + settle, "ok", "warming");
    ens_reg[0x20] = 0x8e;
    measure(restart + settle + 1000, "ok", "invalid");
    ens_reg[0x20] = 0x82;
    s = measure(restart + settle + 2000, "ok", "ok");
    assert(s.eco2_ppm == 1383 && s.tvoc_ppb == 564);
    uint16_t temp_ens = (uint16_t)lround((s.temp_c + 273.15) * 64);
    assert(ens_reg[0x13] + 256 * ens_reg[0x14] == temp_ens);
    assert(ens_reg[0x15] == 0 && ens_reg[0x16] == 100);
    measure(restart + settle + 3000, "ok", "waiting");
    ens_reg[0x20] = 0xc0;
    measure(restart + settle + 4000, "ok", "io_error");
    measure(restart + settle + 5000, "ok", "warming");
    return 0;
}
