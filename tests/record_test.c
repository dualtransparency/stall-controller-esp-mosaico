#include "stall.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/* The printed rows are fixture data for offline export, never physical samples. */
int main(void)
{
    char line[768];
    sample_t s;
    sample_clear(&s, 0, 100);
    assert(sample_json(&s, line, 16) == -1);
    assert(sample_json(&s, line, sizeof(line)) > 0);
    assert(strstr(line, "\"eco2_ppm\":null"));
    assert(strstr(line, "\"temp_c\":null"));
    puts(line);
    sample_clear(&s, 5, 5100);
    s.bme_status = "ok"; s.temp_c = -1; s.rh_pct = 54.3; s.pressure_hpa = 1012.4;
    s.gas_model = "CCS811"; s.gas_status = "warming"; s.mics_status = "warming";
    s.ox_raw = 418; s.red_raw = 517; s.power_raw = 990;
    assert(sample_json(&s, line, sizeof(line)) > 0);
    assert(strstr(line, "\"temp_c\":-1.00"));
    puts(line);
    sample_clear(&s, 1805, 1805100);
    s.gas_model = "CCS811"; s.gas_status = "ok"; s.eco2_ppm = 445; s.tvoc_ppb = 7;
    s.mics_status = "raw_only"; s.ox_raw = 410; s.red_raw = 505; s.power_raw = 997;
    assert(sample_json(&s, line, sizeof(line)) > 0);
    assert(strstr(line, "\"temp_c\":null"));
    assert(strstr(line, "\"eco2_ppm\":445"));
    puts(line);
    return 0;
}
