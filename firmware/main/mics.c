#include "sdkconfig.h"
#include "stall.h"

#include <math.h>

/* Gravity SEN0377, A0=A1=0. Register map and transfer curves from
 * DFRobot_MICS v1.1 (MIT), https://github.com/DFRobot/DFRobot_MICS.
 * The module exposes power mode and ADC channels, with no chip-ID check
 * in the vendor driver. Install only the identified module at 0x75. */
enum {
    MICS_ADDRESS = 0x75,
    REG_OX_HIGH = 0x04,
    REG_POWER_MODE = 0x0a,
    MODE_SLEEP = 0,
    MODE_AWAKE = 1,
    STALL_WARMUP_MS = 30 * 60 * 1000,
};

static bool heating;
static uint64_t heat_start_ms;

#if CONFIG_STALL_MICS_RED_BASELINE > 0
static double estimate(double ratio, double intercept, double slope,
                       double lower_limit, double upper_limit)
{
    double ppm = (intercept - ratio) / slope;
    return ppm >= lower_limit && ppm <= upper_limit ? ppm : NAN;
}
#endif

void mics_sample(sample_t *out)
{
    uint8_t mode;
    if (!reg_read(MICS_ADDRESS, REG_POWER_MODE, &mode, 1)) {
        heating = false;
        out->mics_status = "missing";
        return;
    }
    if (mode == MODE_SLEEP) {
        uint8_t awake = MODE_AWAKE;
        heating = false;
        out->mics_status = reg_write(MICS_ADDRESS, REG_POWER_MODE, &awake, 1)
                           ? "warming" : "io_error";
        return; /* Recheck power state at the next sample. */
    }
    if (mode != MODE_AWAKE) {
        heating = false;
        out->mics_status = "invalid_mode";
        return;
    }
    if (!heating) {
        heat_start_ms = out->ms;
        heating = true;
    }

    uint8_t adc[6];
    if (!reg_read(MICS_ADDRESS, REG_OX_HIGH, adc, sizeof(adc))) {
        heating = false;
        out->mics_status = "io_error";
        return;
    }
    int ox = adc[0] * 256 + adc[1];
    int red = adc[2] * 256 + adc[3];
    int supply = adc[4] * 256 + adc[5];
    if (supply == 0 || supply == UINT16_MAX || supply <= red || supply <= ox) {
        out->mics_status = "invalid_sample";
        return;
    }

    out->ox_raw = ox;
    out->red_raw = red;
    out->power_raw = supply;
    if (out->ms - heat_start_ms < STALL_WARMUP_MS) {
        out->mics_status = "warming";
        return;
    }
#if CONFIG_STALL_MICS_RED_BASELINE > 0
    /* These three outputs are alternative interpretations of one
     * cross-sensitive channel. Keep out-of-range values missing. */
    double ratio = (double)(supply - red) / CONFIG_STALL_MICS_RED_BASELINE;
    out->nh3_est_ppm = estimate(ratio, 0.8, 0.0015, 1, 500);
    out->ch4_est_ppm = estimate(ratio, 0.786, 0.000023, 1000, 25000);
    out->co_est_ppm = estimate(ratio, 0.425, 0.000405, 1, 1000);
    out->mics_status = isfinite(out->nh3_est_ppm) || isfinite(out->co_est_ppm) ||
                       isfinite(out->ch4_est_ppm) ? "estimated" : "outside_curve";
#else
    out->mics_status = "raw_only";
#endif
}
