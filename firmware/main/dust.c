#include "sdkconfig.h"
#include "stall.h"

#if CONFIG_STALL_SHARP_DUST

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_timer.h"

enum {
    SHARP_ADC = GPIO_NUM_47,
    SHARP_LED = GPIO_NUM_17,
    MAX_EDGE_GAP_US = 5,
    READ_START_US = 280,
    READ_DEADLINE_US = 315,
};

static adc_oneshot_unit_handle_t adc;
static adc_channel_t channel;
static int64_t ready_us;
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
static adc_cali_handle_t calibration;
#endif

static bool start_sensor(void)
{
    adc_unit_t unit;
    if (adc_oneshot_io_to_channel(SHARP_ADC, &unit, &channel) != ESP_OK ||
        unit != ADC_UNIT_1) {
        return false;
    }
    const adc_oneshot_unit_init_cfg_t unit_config = {.unit_id = unit};
    const adc_oneshot_chan_cfg_t channel_config = {
        .atten = ADC_ATTEN_DB_0, .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_oneshot_new_unit(&unit_config, &adc) != ESP_OK) {
        return false;
    }
    /* Hardware times the LED pulse even if an ADC read is interrupted. */
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .timer_num = LEDC_TIMER_3,
        .duty_resolution = LEDC_TIMER_13_BIT, .freq_hz = 100, .clk_cfg = LEDC_AUTO_CLK,
    };
    const ledc_channel_config_t pwm = {
        .gpio_num = SHARP_LED, .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_7, .timer_sel = LEDC_TIMER_3, .duty = 262,
    };
    if (adc_oneshot_config_channel(adc, channel, &channel_config) != ESP_OK ||
        ledc_timer_config(&timer) != ESP_OK) {
        goto fail_adc;
    }
    if (ledc_channel_config(&pwm) != ESP_OK ||
        gpio_input_enable(SHARP_LED) != ESP_OK) {
        ledc_stop(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_7, 0);
        goto fail_adc;
    }

#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    const adc_cali_line_fitting_config_t fit = {
        .unit_id = unit, .atten = ADC_ATTEN_DB_0, .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    if (adc_cali_create_scheme_line_fitting(&fit, &calibration) != ESP_OK) {
        calibration = NULL;
    }
#endif
    ready_us = esp_timer_get_time() + 1000000;
    return true;

fail_adc:
    adc_oneshot_del_unit(adc);
    adc = NULL;
    return false;
}

/* Bracket the PWM rising edge by two reads of the pin itself. At 1 Hz
 * telemetry we spend at most 22 ms per sample looking for a fresh edge.
 * Skip a preempted acquisition instead of reporting the LED-off voltage. */
static const char *read_pulse(int *raw)
{
    int64_t deadline = esp_timer_get_time() + 22000;
    int64_t last_low = 0;
    while (esp_timer_get_time() < deadline) {
        int64_t before = esp_timer_get_time();
        int level = gpio_get_level(SHARP_LED);
        int64_t after = esp_timer_get_time();
        if (!level) {
            last_low = before;
            continue;
        }
        if (!last_low || after - last_low > MAX_EDGE_GAP_US) {
            continue;
        }
        int64_t edge = last_low + (after - last_low) / 2;
        int64_t elapsed;
        do {
            elapsed = esp_timer_get_time() - edge;
        } while (elapsed < READ_START_US);
        if (elapsed > READ_START_US + MAX_EDGE_GAP_US) {
            return "timing_miss";
        }

        esp_err_t result = adc_oneshot_read(adc, channel, raw);
        if (result != ESP_OK) {
            return "adc_error";
        }
        if (esp_timer_get_time() - edge > READ_DEADLINE_US) {
            return "timing_miss";
        }
        return NULL;
    }
    return "timing_miss";
}

void dust_sample(sample_t *out)
{
    if (!adc && !start_sensor()) {
        out->dust_status = "init_error";
        return;
    }
    if (esp_timer_get_time() < ready_us) {
        out->dust_status = "warming";
        return;
    }
    int raw;
    const char *error = read_pulse(&raw);
    if (error) {
        out->dust_status = error;
        return;
    }
    out->dust_adc = raw;
    out->dust_status = "raw_only";
#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    /* S31 has distinct N/P side calibration and requires the channel API. */
    int mv;
    if (calibration &&
        adc_cali_chan_raw_to_voltage(calibration, channel, raw, &mv) == ESP_OK &&
        mv >= 0 && mv < 2000) {
        out->dust_mv = (mv * 147 + 23) / 47;
        out->dust_status = "voltage";
    }
#endif
}

#else

void dust_sample(sample_t *out)
{
    out->dust_status = "disabled";
}

#endif
