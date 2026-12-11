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

static rb_display_t g_disp;
static int          g_has_disp = 0;
static rb_switch_t  g_led_sw;
static rb_slider_t  g_bright_sl;
static rb_button_t  g_reset_btn;

static uint32_t g_clicks = 0;
static int      g_led_on = 1;
static int32_t  g_bright = 40;

static void sync_outputs(void) {
    if (bsp_caps() & BOARD_CAP_LED) {
        uint8_t v = g_led_on ? (uint8_t)((g_bright * 128) / 100) : 0;
        bsp_led_rgb(0, v, v);
    }
    if (!g_has_disp) return;

    uint16_t card_bg = RBGFX_RGB(16, 22, 32);
    uint16_t bar_bg  = RBGFX_RGB(34, 42, 56);
    uint16_t accent  = g_led_on ? RBGFX_CYAN : RBGFX_RGB(90, 98, 112);

    rbgfx_fill_round_rect(&g_disp.gfx, 10, 28, 300, 38, 6, card_bg);
    rbgfx_fill_rect(&g_disp.gfx, 14, 28, 292, 3, accent);
    rbgfx_fill_circle(&g_disp.gfx, 26, 48, 7, g_led_on ? RBGFX_CYAN : RBGFX_RGB(48, 54, 64));
    rbgfx_text_fmt(&g_disp.gfx, 40, 40, RBGFX_WHITE, card_bg,
                   "LED:%-3s  Clicks:%lu", g_led_on ? "ON" : "OFF", (unsigned long)g_clicks);

    /* Mini brightness infographic bar on the right */
    rbgfx_fill_round_rect(&g_disp.gfx, 198, 41, 74, 12, 3, bar_bg);
    uint16_t fill_w = (uint16_t)((g_bright * 74) / 100);
    if (fill_w > 3) {
        rbgfx_fill_round_rect(&g_disp.gfx, 198, 41, fill_w, 12, 3,
                              g_led_on ? RBGFX_GREEN : RBGFX_RGB(90, 98, 112));
    }
    rbgfx_text_fmt(&g_disp.gfx, 276, 40, accent, card_bg, "%3ld%%", (long)g_bright);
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

    if (rb_display_open(&g_disp) != 0) return;
    g_has_disp = 1;

    rbgfx_fill(&g_disp.gfx, RBGFX_BLACK);
    rbgfx_text(&g_disp.gfx, 10, 4, "07 UI Widgets", RBGFX_GRAY, RBGFX_BLACK);
    rbgfx_text(&g_disp.gfx, 246, 4, "TOUCH UI", RBGFX_RGB(120, 130, 145), RBGFX_BLACK);
    rbgfx_hline(&g_disp.gfx, 10, 22, 300, RBGFX_RGB(34, 42, 56));

    rb_switch_init(&g_led_sw);
    g_led_sw.base.disp = &g_disp;
    g_led_sw.base.visible = 1;
    g_led_sw.base.rect = (rb_rect_t){ 10, 74, 145, 62 };
    rb_switch_set_labels(&g_led_sw, "LED ON", "LED OFF");
    rb_switch_set_on(&g_led_sw, g_led_on);
    rb_switch_set_on_change(&g_led_sw, on_switch, NULL);
    (void)rb_switch_apply_geometry(&g_led_sw);
    rb_switch_redraw(&g_led_sw);

    rb_button_init(&g_reset_btn);
    g_reset_btn.base.disp = &g_disp;
    g_reset_btn.base.visible = 1;
    g_reset_btn.base.rect = (rb_rect_t){ 165, 74, 145, 62 };
    rb_button_set_full_cell(&g_reset_btn, 1);
    rb_button_set_label(&g_reset_btn, "Reset (50%)");
    rb_button_set_style(&g_reset_btn, RB_STYLE_PRIMARY);
    rb_button_set_on_event(&g_reset_btn, on_button, NULL);
    (void)rb_button_apply_geometry(&g_reset_btn);
    rb_button_redraw(&g_reset_btn);

    rb_slider_init(&g_bright_sl);
    g_bright_sl.base.disp = &g_disp;
    g_bright_sl.base.visible = 1;
    g_bright_sl.base.rect = (rb_rect_t){ 10, 146, 300, 82 };
    rb_slider_set_label(&g_bright_sl, "BRIGHTNESS LEVEL");
    rb_slider_set_range(&g_bright_sl, 0, 100);
    rb_slider_set_value(&g_bright_sl, g_bright);
    rb_slider_set_show_value(&g_bright_sl, 1);
    rb_slider_set_show_fill(&g_bright_sl, 1);
    rb_slider_set_on_change(&g_bright_sl, on_slider, NULL);
    (void)rb_slider_apply_geometry(&g_bright_sl);
    rb_slider_redraw(&g_bright_sl);

    sync_outputs();
    rb_display_flush(&g_disp);

    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            (void)rb_switch_feed_touch(&g_led_sw, &smp);
            (void)rb_button_feed_touch(&g_reset_btn, &smp);
            (void)rb_slider_feed_touch(&g_bright_sl, &smp);
            rb_display_flush(&g_disp);
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}
