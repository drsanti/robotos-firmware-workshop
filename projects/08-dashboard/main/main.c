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

    rb_screen_t scr;
    rb_layout_t root, top_row;
    rb_label_t  title;

    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 3, 1, 6);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "08 Dashboard");
    rb_layout_add(&root, &title.base);

    rb_layout_init(&top_row, &scr, RB_LAYOUT_COLS, 1, 2, 6);
    rb_gauge_init(&g_gauge);
    rb_gauge_set_label(&g_gauge, "Load");
    rb_gauge_set_unit(&g_gauge, "%");
    rb_gauge_set_range(&g_gauge, 0, 100);
    rb_gauge_set_bands(&g_gauge, 65, 85);
    rb_gauge_set_value(&g_gauge, g_setpoint);
    rb_layout_add(&top_row, &g_gauge.base);

    rb_chart_init(&g_chart);
    rb_chart_set_mode(&g_chart, RB_CHART_MODE_HISTORY);
    rb_chart_set_history(&g_chart, g_hist, 180);
    rb_chart_set_channels(&g_chart, 1);
    rb_chart_set_channel_label(&g_chart, 0, "load");
    rb_chart_set_range(&g_chart, 0.0f, 100.0f);
    rb_layout_add(&top_row, &g_chart.base);
    rb_layout_add(&root, &top_row.base);

    rb_slider_init(&g_slider);
    rb_slider_set_label(&g_slider, "SETPOINT");
    rb_slider_set_range(&g_slider, 0, 100);
    rb_slider_set_value(&g_slider, g_setpoint);
    rb_slider_set_show_value(&g_slider, 1);
    rb_slider_set_show_fill(&g_slider, 1);
    rb_slider_set_on_change(&g_slider, on_slider_change, NULL);
    rb_layout_add(&root, &g_slider.base);

    rb_screen_reflow(&scr);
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
