/*
 * 08-dashboard — ROBOTOS Firmware Workshop (Level 2)
 *
 * Demonstrates:
 *   1. Multi-row / multi-column dashboard layout
 *   2. Live rb_gauge_t with warning/danger bands
 *   3. Scrolling rb_chart_t history driven by an interactive rb_slider_t
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb_chart.h"
#include "rb_gauge.h"
#include "rb_label.h"
#include "rb_screen.h"
#include "rb_slider.h"

static float       g_hist[180];
static rb_gauge_t  g_gauge;
static rb_chart_t  g_chart;
static rb_slider_t g_slider;
static int32_t     g_setpoint = 45;

static void on_slider_change(rb_slider_t *s, int32_t val, void *user) {
    (void)s; (void)user;
    g_setpoint = val;
    rb_gauge_set_value(&g_gauge, val);
    printf("DASHBOARD setpoint=%ld\n", (long)val);
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) return;

    rbgfx_fill(&disp.gfx, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 10, 4, "08 Dashboard", RBGFX_GRAY, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 208, 4, "GAUGE + CHART", RBGFX_RGB(120, 130, 145), RBGFX_BLACK);
    rbgfx_hline(&disp.gfx, 10, 22, 300, RBGFX_RGB(34, 42, 56));

    /* Infographic card frames behind Gauge & Chart */
    uint16_t card_bg = RBGFX_RGB(16, 22, 32);
    rbgfx_fill_round_rect(&disp.gfx, 8, 28, 134, 136, 8, card_bg);
    rbgfx_fill_rect(&disp.gfx, 14, 28, 122, 3, RBGFX_CYAN);
    rbgfx_fill_round_rect(&disp.gfx, 148, 28, 164, 136, 8, card_bg);
    rbgfx_fill_rect(&disp.gfx, 154, 28, 152, 3, RBGFX_GREEN);

    rb_gauge_init(&g_gauge);
    g_gauge.base.disp = &disp;
    g_gauge.base.visible = 1;
    g_gauge.base.background = card_bg;
    g_gauge.base.rect = (rb_rect_t){ 12, 34, 126, 126 };
    rb_gauge_set_label(&g_gauge, "Load");
    rb_gauge_set_unit(&g_gauge, "%");
    rb_gauge_set_range(&g_gauge, 0, 100);
    rb_gauge_set_bands(&g_gauge, 65, 85);
    rb_gauge_set_value(&g_gauge, g_setpoint);
    (void)rb_gauge_apply_geometry(&g_gauge);
    rb_gauge_redraw(&g_gauge);

    rb_chart_init(&g_chart);
    g_chart.base.disp = &disp;
    g_chart.base.visible = 1;
    g_chart.base.background = card_bg;
    g_chart.base.rect = (rb_rect_t){ 152, 34, 156, 126 };
    rb_chart_set_mode(&g_chart, RB_CHART_MODE_HISTORY);
    rb_chart_set_history(&g_chart, g_hist, 180);
    rb_chart_set_channels(&g_chart, 1);
    rb_chart_set_channel_label(&g_chart, 0, "load");
    rb_chart_set_range(&g_chart, 0.0f, 100.0f);
    (void)rb_chart_apply_geometry(&g_chart);

    rb_slider_init(&g_slider);
    g_slider.base.disp = &disp;
    g_slider.base.visible = 1;
    g_slider.base.rect = (rb_rect_t){ 10, 170, 300, 62 };
    rb_slider_set_label(&g_slider, "SETPOINT");
    rb_slider_set_range(&g_slider, 0, 100);
    rb_slider_set_value(&g_slider, g_setpoint);
    rb_slider_set_show_value(&g_slider, 1);
    rb_slider_set_show_fill(&g_slider, 1);
    rb_slider_set_on_change(&g_slider, on_slider_change, NULL);
    (void)rb_slider_apply_geometry(&g_slider);
    rb_slider_redraw(&g_slider);

    rb_display_flush(&disp);

    uint32_t tick = 0;
    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            (void)rb_slider_feed_touch(&g_slider, &smp);
        }
        if ((tick % 5u) == 0u) {
            float v = (float)g_setpoint;
            rb_chart_push_frame(&g_chart, &v, 1);
        }
        rb_display_flush(&disp);
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
