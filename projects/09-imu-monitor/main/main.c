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

    rb_screen_t scr;
    rb_layout_t root;
    rb_label_t  title, readout_acc, readout_gyro;
    rb_chart_t  chart;

    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 4, 1, 4);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "09 IMU Monitor");
    rb_layout_add(&root, &title.base);

    rb_label_init(&readout_acc);
    rb_layout_add(&root, &readout_acc.base);

    rb_label_init(&readout_gyro);
    rb_layout_add(&root, &readout_gyro.base);

    rb_chart_init(&chart);
    rb_chart_set_mode(&chart, RB_CHART_MODE_HISTORY);
    rb_chart_set_history(&chart, g_acc_hist, 180);
    rb_chart_set_channels(&chart, 3);
    rb_chart_set_channel_label(&chart, 0, "ax");
    rb_chart_set_channel_label(&chart, 1, "ay");
    rb_chart_set_channel_label(&chart, 2, "az");
    rb_chart_set_range(&chart, -20.0f, 20.0f);
    rb_layout_add(&root, &chart.base);

    rb_screen_reflow(&scr);

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        rb_label_printf(&readout_acc, "No IMU on %s (flash to ws28p)", bsp_hw_model());
        rb_display_flush(&disp);
        printf("Board '%s' has no IMU; flash to ws28p.\n", bsp_hw_model());
        return;
    }

    uint32_t tick = 0;
    while (1) {
        float acc[3] = {0}, gyro[3] = {0};
        if (bsp_imu_read(acc, gyro) == 0) {
            rb_chart_push_frame(&chart, acc, 3);
            if ((tick % 5u) == 0u) {
                rb_label_printf(&readout_acc, "Acc m/s2: %+5.2f %+5.2f %+5.2f",
                                (double)acc[0], (double)acc[1], (double)acc[2]);
                rb_label_printf(&readout_gyro, "Gyr rad/s:%+5.2f %+5.2f %+5.2f",
                                (double)gyro[0], (double)gyro[1], (double)gyro[2]);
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
