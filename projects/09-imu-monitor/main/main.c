/*
 * 09-imu-monitor — ROBOTOS Firmware Workshop (Level 3, WS28P)
 *
 * Demonstrates:
 *   1. Checking BOARD_CAP_IMU before reading bsp_imu_read()
 *   2. Acquiring 6-axis SI units: accel (m/s^2) and gyro (rad/s) at 50 Hz
 *   3. Plotting real-time 3-axis accelerometer curves via rb_chart_t
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb_chart.h"
#include "rb_label.h"
#include "rb_screen.h"

static float g_acc_hist[180 * 3];

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) return;

    rbgfx_fill(&disp.gfx, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 10, 4, "09 IMU Monitor", RBGFX_GRAY, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 216, 4, "50 Hz 6-AXIS", RBGFX_RGB(120, 130, 145), RBGFX_BLACK);
    rbgfx_hline(&disp.gfx, 8, 20, 304, RBGFX_RGB(34, 42, 56));

    rb_chart_t chart;
    rb_chart_init(&chart);
    chart.base.disp = &disp;
    chart.base.visible = 1;
    chart.base.rect = (rb_rect_t){ 8, 86, 304, 146 };
    rb_chart_set_mode(&chart, RB_CHART_MODE_HISTORY);
    rb_chart_set_history(&chart, g_acc_hist, 180);
    rb_chart_set_channels(&chart, 3);
    rb_chart_set_channel_label(&chart, 0, "ax");
    rb_chart_set_channel_label(&chart, 1, "ay");
    rb_chart_set_channel_label(&chart, 2, "az");
    rb_chart_set_range(&chart, -20.0f, 20.0f);
    (void)rb_chart_apply_geometry(&chart);

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        uint16_t card_bg = RBGFX_RGB(16, 22, 32);
        rbgfx_fill_round_rect(&disp.gfx, 8, 26, 304, 52, 6, card_bg);
        rbgfx_text_fmt(&disp.gfx, 18, 44, RBGFX_RED, card_bg,
                       "No IMU on %s (flash to ws28p)", bsp_hw_model());
        rb_display_flush(&disp);
        printf("Board '%s' has no IMU; flash to ws28p.\n", bsp_hw_model());
        return;
    }

    const char *axis_lbls[3] = { "X-AXIS", "Y-AXIS", "Z-AXIS" };
    const uint16_t axis_cols[3] = { RBGFX_RED, RBGFX_GREEN, RBGFX_CYAN };
    const uint16_t card_bg = RBGFX_RGB(16, 22, 32);
    const uint16_t muted   = RBGFX_RGB(130, 140, 155);

    uint32_t tick = 0;
    while (1) {
        float acc[3] = {0}, gyro[3] = {0};
        if (bsp_imu_read(acc, gyro) == 0) {
            rb_chart_push_frame(&chart, acc, 3);
            if ((tick % 5u) == 0u) {
                for (int i = 0; i < 3; i++) {
                    int16_t cx = (int16_t)(8 + i * 103);
                    rbgfx_fill_round_rect(&disp.gfx, cx, 24, 98, 56, 6, card_bg);
                    rbgfx_fill_rect(&disp.gfx, cx + 4, 24, 90, 3, axis_cols[i]);
                    rbgfx_text(&disp.gfx, (int16_t)(cx + 8), 30, axis_lbls[i], axis_cols[i], card_bg);
                    rbgfx_text_fmt(&disp.gfx, (int16_t)(cx + 8), 46, RBGFX_WHITE, card_bg,
                                   "A:%+5.1f", (double)acc[i]);
                    rbgfx_text_fmt(&disp.gfx, (int16_t)(cx + 8), 62, muted, card_bg,
                                   "G:%+5.1f", (double)gyro[i]);
                }
            }
            if ((tick % 25u) == 0u) {
                printf("IMU acc=[%.2f, %.2f, %.2f] gyro=[%.2f, %.2f, %.2f]\n",
                       (double)acc[0], (double)acc[1], (double)acc[2],
                       (double)gyro[0], (double)gyro[1], (double)gyro[2]);
            }
        }
        rb_display_flush(&disp);
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20)); /* 50 Hz */
    }
}
