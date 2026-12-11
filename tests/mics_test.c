/* Host-side I2C fixture. See docs/requirements.md for both build profiles. */
#include "sdkconfig.h"
#include "stall.h"

#include <assert.h>
#include <math.h>
#include <string.h>

static int mode, rx_red = 700;
static bool connected = true, adc_ok = true, writable = true;

bool reg_read(uint8_t addr, uint8_t reg, uint8_t *data, size_t n)
{
    assert(addr == 0x75);
    if (!connected) return false;
    if (reg == 0x0a) {
        assert(n == 1);
        data[0] = mode;
        return true;
    }
    assert(reg == 4 && n == 6);
    const uint8_t frame[] = {0, 160, rx_red >> 8, rx_red & 0xff, 3, 232};
    memcpy(data, frame, 6);
    return adc_ok;
}

bool reg_write(uint8_t addr, uint8_t reg, const uint8_t *data, size_t n)
{
    assert(addr == 0x75 && reg == 0x0a && n == 1 && *data == 1);
    if (writable) mode = 1;
    return writable;
}

static sample_t sample(uint64_t ms, const char *status)
{
    sample_t s = {.ms = ms, .nh3_est_ppm = NAN, .co_est_ppm = NAN,
                  .ch4_est_ppm = NAN, .red_raw = -1};
    mics_sample(&s);
    assert(strcmp(s.mics_status, status) == 0);
    return s;
}

int main(void)
{
    const unsigned settle = 1800000;
    writable = false;
    sample(0, "io_error");
    writable = true;
    sample(1000, "warming");
    assert(mode == 1);
    sample_t warm = sample(2000, "warming");
    assert(warm.red_raw == 700 && warm.ox_raw == 160 && warm.power_raw == 1000);
    assert(isnan(warm.nh3_est_ppm));
    sample(2000 + settle - 1, "warming");
#if CONFIG_STALL_MICS_RED_BASELINE == 1000
    sample_t est = sample(2000 + settle, "estimated");
    assert(fabs(est.nh3_est_ppm - 333.333333) < 0.01);
    assert(fabs(est.co_est_ppm - 308.641975) < 0.01);
    assert(fabs(est.ch4_est_ppm - 21130.43478) < 0.01);
    rx_red = 50;  /* Ratio 0.95, below all three curves' detection limits. */
    est = sample(3000 + settle, "outside_curve");
    assert(isnan(est.nh3_est_ppm) && isnan(est.co_est_ppm) && isnan(est.ch4_est_ppm));
    rx_red = 999; /* Ratio 0.001, above all three upper limits. */
    sample(4000 + settle, "outside_curve");
#else
    assert(CONFIG_STALL_MICS_RED_BASELINE == 0);
    sample_t raw = sample(2000 + settle, "raw_only");
    assert(isnan(raw.nh3_est_ppm) && isnan(raw.co_est_ppm) && isnan(raw.ch4_est_ppm));
#endif
    rx_red = 1001;
    assert(sample(5000 + settle, "invalid_sample").red_raw == -1);
    rx_red = 700;
    adc_ok = false;
    sample(6000 + settle, "io_error");
    adc_ok = true;
    sample(7000 + settle, "warming");
    connected = false;
    sample(8000 + settle, "missing");
    connected = true;
    mode = 255;
    sample(9000 + settle, "invalid_mode");
    mode = 1;
    sample(10000 + settle, "warming");
    return 0;
}
