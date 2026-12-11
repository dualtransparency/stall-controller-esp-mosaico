#include "stall.h"
#include <inttypes.h>
#include <math.h>
#include <stdio.h>

void sample_clear(sample_t *s, unsigned seq, uint64_t ms)
{
    *s = (sample_t){
        .seq = seq, .ms = ms, .bme_status = "missing", .gas_model = "unknown",
        .gas_status = "missing", .mics_status = "missing", .dust_status = "disabled",
        .temp_c = NAN, .rh_pct = NAN, .pressure_hpa = NAN, .nh3_est_ppm = NAN,
        .co_est_ppm = NAN, .ch4_est_ppm = NAN, .eco2_ppm = -1, .tvoc_ppb = -1,
        .ox_raw = -1, .red_raw = -1, .power_raw = -1, .dust_adc = -1, .dust_mv = -1,
    };
}

static void decimal(char value[20], double number)
{
    if (isfinite(number)) snprintf(value, 20, "%.2f", number);
    else snprintf(value, 20, "null");
}

static void count(char value[20], int number)
{
    if (number >= 0) snprintf(value, 20, "%d", number);
    else snprintf(value, 20, "null");
}

int sample_json(const sample_t *s, char *buf, size_t n)
{
    char t[20], rh[20], p[20], co2[20], voc[20], ox[20], red[20], power[20];
    char nh3[20], co[20], ch4[20], adc[20], mv[20];
    decimal(t, s->temp_c); decimal(rh, s->rh_pct); decimal(p, s->pressure_hpa);
    decimal(nh3, s->nh3_est_ppm); decimal(co, s->co_est_ppm); decimal(ch4, s->ch4_est_ppm);
    count(co2, s->eco2_ppm); count(voc, s->tvoc_ppb);
    count(ox, s->ox_raw); count(red, s->red_raw); count(power, s->power_raw);
    count(adc, s->dust_adc); count(mv, s->dust_mv);
    int len = snprintf(buf, n,
        "{\"schema\":1,\"seq\":%u,\"uptime_ms\":%" PRIu64 ",\"pump\":\"disabled\","
        "\"bme\":\"%s\",\"temp_c\":%s,\"rh_pct\":%s,\"pressure_hpa\":%s,"
        "\"gas_model\":\"%s\",\"gas\":\"%s\",\"eco2_ppm\":%s,\"tvoc_ppb\":%s,"
        "\"mics\":\"%s\",\"ox_raw\":%s,\"red_raw\":%s,\"power_raw\":%s,"
        "\"nh3_est_ppm\":%s,\"co_est_ppm\":%s,\"ch4_est_ppm\":%s,"
        "\"dust\":\"%s\",\"dust_adc\":%s,\"dust_vo_mv\":%s}",
        s->seq, s->ms, s->bme_status, t, rh, p, s->gas_model, s->gas_status, co2, voc,
        s->mics_status, ox, red, power, nh3, co, ch4, s->dust_status, adc, mv);
    return len >= 0 && (size_t)len < n ? len : -1;
}
