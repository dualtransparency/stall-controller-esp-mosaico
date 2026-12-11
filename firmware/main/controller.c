#include "stall.h"
#include "session.h"
#include "bsp/esp_mosaico.h"
#include "bsp/subboard.h"
#include "esp_iris.h"
#include "iris_ota_support.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>

static lv_obj_t *readings, *logging, *finish_button;
static atomic_bool finish_requested;

static void finish_cb(lv_event_t *e)
{
    (void)e;
    atomic_store(&finish_requested, true);
}

static lv_obj_t *label(lv_obj_t *parent, int x, int y, uint32_t color)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    lv_label_set_text(l, "");
    return l;
}

static bool start_ui(void)
{
    if (!bsp_display_start() || !bsp_display_lock(500)) return false;
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x10222a), 0);
    lv_obj_t *title = label(screen, 30, 26, 0xaee5cd);
    lv_label_set_text(title, "STALL CONTROLLER    /    BENCH");
    readings = label(screen, 30, 73, 0xf3f6f2);
    lv_obj_set_style_text_line_space(readings, 7, 0);
    logging = label(screen, 30, 342, 0xe4cf9c);
    finish_button = lv_button_create(screen);
    lv_obj_set_pos(finish_button, 30, 403);
    lv_obj_set_size(finish_button, 210, 49);
    lv_obj_t *caption = lv_label_create(finish_button);
    lv_label_set_text(caption, "Finish recording");
    lv_obj_center(caption);
    lv_obj_add_event_cb(finish_button, finish_cb, LV_EVENT_CLICKED, NULL);
    bsp_display_unlock();
    bsp_display_brightness_set(45);
    return true;
}

static const char *number(double value, char buf[20])
{
    if (!isfinite(value)) return "--";
    snprintf(buf, 20, "%.1f", value);
    return buf;
}

static void update_ui(const sample_t *s, bool stopped)
{
    if (!readings || !bsp_display_lock(50)) return;
    char t[20], h[20], p[20], e[20], v[20], d[20], a[20], c[20], m[20], line[620];
    snprintf(line, sizeof(line),
        "Temperature    %s C     RH    %s %%\nPressure    %s hPa     [%s]\n\n"
        "%s    %s\neCO2    %s ppm     TVOC    %s ppb\n\n"
        "MiCS    %s\nNH3 / CO / CH4 est.    %s / %s / %s ppm\n"
        "Dust    %s counts     [%s]\nSample pump    OFF",
        number(s->temp_c,t),
        number(s->rh_pct,h), number(s->pressure_hpa,p), s->bme_status,
        s->gas_model, s->gas_status, number(s->eco2_ppm >= 0 ? s->eco2_ppm : NAN,e), number(s->tvoc_ppb >= 0 ? s->tvoc_ppb : NAN,v),
        s->mics_status, number(s->nh3_est_ppm,a), number(s->co_est_ppm,c), number(s->ch4_est_ppm,m),
        number(s->dust_adc >= 0 ? s->dust_adc : NAN,d), s->dust_status);
    lv_label_set_text(readings, line);
    snprintf(line, sizeof(line), "Sample %u   |   Log: %s\n%s", s->seq, session_status(), session_file());
    lv_label_set_text(logging, line);
    if (stopped) lv_obj_add_state(finish_button, LV_STATE_DISABLED);
    bsp_display_unlock();
}

void app_main(void)
{
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_iris_boot_probe());
    ESP_ERROR_CHECK(nvs_flash_init());
    session_register();
    iris_ota_support_start();
    bool display = start_ui();
    ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_subboard_init());
    session_mount();
    ESP_LOGI("stall", "schema=1 pump=disabled display=%s", display ? "ok" : "unavailable");
    bool stopped = false;
    unsigned seq = 0;
    TickType_t next = xTaskGetTickCount();
    for (;;) {
        sample_t sample;
        sample_clear(&sample, seq, esp_timer_get_time() / 1000);
        env_sample(&sample);
        mics_sample(&sample);
        dust_sample(&sample);
        if (atomic_exchange(&finish_requested, false)) {
            stopped = true;
            session_stop();
        }
        char json[768];
        if (sample_json(&sample, json, sizeof(json)) > 0) {
            /* CDC0 text stream is usable with sensors absent or storage offline. */
            printf("STALL %s\n", json);
            if (seq % 5 == 0 && !stopped) session_write(json);
        }
        update_ui(&sample, stopped);
        if (seq++ == 0 && display) ESP_ERROR_CHECK_WITHOUT_ABORT(esp_iris_mark_healthy());
        if (xTaskDelayUntil(&next, pdMS_TO_TICKS(1000)) == pdFALSE) next = xTaskGetTickCount();
    }
}
