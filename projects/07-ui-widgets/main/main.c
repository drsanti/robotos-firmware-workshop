/*
 * 07-ui-widgets — ROBOTOS Firmware Workshop (Level 2)
 *
 * Demonstrates:
 *   1. Declarative layout tree (rb_screen_t -> rb_layout_t -> widgets)
 *   2. Interactive rb_button_t, rb_switch_t, and rb_slider_t with callbacks
 *   3. Driving optional board LED brightness from widget state
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb_button.h"
#include "rb_label.h"
#include "rb_screen.h"
#include "rb_slider.h"
#include "rb_switch.h"

static rb_label_t  g_status;
static rb_switch_t g_led_sw;
static rb_slider_t g_bright_sl;
static rb_button_t g_reset_btn;

static uint32_t g_clicks = 0;
static int      g_led_on = 1;
static int32_t  g_bright = 40;

static void sync_outputs(void) {
    if (bsp_caps() & BOARD_CAP_LED) {
        uint8_t v = g_led_on ? (uint8_t)((g_bright * 128) / 100) : 0;
        bsp_led_rgb(0, v, v);
    }
    rb_label_printf(&g_status, "LED:%s Bright:%ld%% Clicks:%lu",
                    g_led_on ? "ON" : "OFF", (long)g_bright, (unsigned long)g_clicks);
}

static void on_switch(rb_switch_t *sw, int on, void *user) {
    (void)sw; (void)user;
    g_led_on = on;
    printf("WIDGET switch=%d\n", on);
    sync_outputs();
}

static void on_slider(rb_slider_t *s, int32_t val, void *user) {
    (void)s; (void)user;
    g_bright = val;
    printf("WIDGET slider=%ld\n", (long)val);
    sync_outputs();
}

static void on_button(rb_button_t *btn, rb_button_event_t ev, void *user) {
    (void)btn; (void)user;
    if (ev != RB_BUTTON_EV_CLICK) return;
    g_clicks++;
    g_led_on = 1;
    g_bright = 50;
    rb_switch_set_on(&g_led_sw, 1);
    rb_slider_set_value(&g_bright_sl, 50);
    printf("WIDGET reset_clicks=%lu\n", (unsigned long)g_clicks);
    sync_outputs();
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) return;

    rb_screen_t scr;
    rb_layout_t root, row_mid;
    rb_label_t  title;

    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 4, 1, 8);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "07 UI Widgets");
    rb_layout_add(&root, &title.base);

    rb_label_init(&g_status);
    rb_label_set_align(&g_status, RB_LABEL_ALIGN_CENTER);
    rb_layout_add(&root, &g_status.base);

    rb_layout_init(&row_mid, &scr, RB_LAYOUT_COLS, 1, 2, 8);
    rb_switch_init(&g_led_sw);
    rb_switch_set_labels(&g_led_sw, "LED ON", "LED OFF");
    rb_switch_set_on(&g_led_sw, g_led_on);
    rb_switch_set_on_change(&g_led_sw, on_switch, NULL);
    rb_layout_add(&row_mid, &g_led_sw.base);

    rb_button_init(&g_reset_btn);
    rb_button_set_label(&g_reset_btn, "Reset (50%)");
    rb_button_set_style(&g_reset_btn, RB_STYLE_PRIMARY);
    rb_button_set_on_event(&g_reset_btn, on_button, NULL);
    rb_layout_add(&row_mid, &g_reset_btn.base);
    rb_layout_add(&root, &row_mid.base);

    rb_slider_init(&g_bright_sl);
    rb_slider_set_label(&g_bright_sl, "LEVEL");
    rb_slider_set_range(&g_bright_sl, 0, 100);
    rb_slider_set_value(&g_bright_sl, g_bright);
    rb_slider_set_show_value(&g_bright_sl, 1);
    rb_slider_set_show_fill(&g_bright_sl, 1);
    rb_slider_set_on_change(&g_bright_sl, on_slider, NULL);
    rb_layout_add(&root, &g_bright_sl.base);

    rb_screen_reflow(&scr);
    sync_outputs();
    rb_display_flush(&disp);

    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            (void)rb_switch_feed_touch(&g_led_sw, &smp);
            (void)rb_button_feed_touch(&g_reset_btn, &smp);
            (void)rb_slider_feed_touch(&g_bright_sl, &smp);
            rb_display_flush(&disp);
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}
