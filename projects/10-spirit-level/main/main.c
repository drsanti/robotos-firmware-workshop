/*
 * 10-spirit-level — ROBOTOS Firmware Workshop (Level 3, WS28P)
 *
 * Demonstrates:
 *   1. Conventional tilt estimation directly from gravity on ax/ay
 *   2. Rendering a spirit-level bubble with rb_level_t
 *   3. Comparing static tilt physics vs. dynamic linear acceleration
 */
#include <math.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb_label.h"
#include "rb_level.h"
#include "rb_screen.h"

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) return;

    rb_screen_t scr;
    rb_layout_t root;
    rb_label_t  title, angles, note;
    rb_level_t  level;

    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 4, 1, 4);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "10 Spirit Level");
    rb_layout_add(&root, &title.base);

    rb_level_init(&level);
    rb_level_set_show_cross(&level, 1);
    rb_level_set_live(&level, 1);
    rb_layout_add(&root, &level.base);

    rb_label_init(&angles);
    rb_label_set_align(&angles, RB_LABEL_ALIGN_CENTER);
    rb_layout_add(&root, &angles.base);

    rb_label_init(&note);
    rb_label_set_align(&note, RB_LABEL_ALIGN_CENTER);
    rb_label_set_text(&note, "Tilt uses gravity; shaking adds error!");
    rb_layout_add(&root, &note.base);

    rb_screen_reflow(&scr);

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        rb_label_printf(&angles, "No IMU on %s (flash to ws28p)", bsp_hw_model());
        rb_display_flush(&disp);
        return;
    }

    uint32_t tick = 0;
    while (1) {
        float acc[3] = {0}, gyro[3] = {0};
        if (bsp_imu_read(acc, gyro) == 0) {
            rb_level_set_accel_mps2(&level, acc[0], acc[1]);
            float roll_deg  = atan2f(acc[1], acc[2]) * 57.29578f;
            float pitch_deg = atan2f(-acc[0], sqrtf(acc[1] * acc[1] + acc[2] * acc[2])) * 57.29578f;
            if ((tick % 5u) == 0u) {
                rb_label_printf(&angles, "Pitch:%+5.1f deg  Roll:%+5.1f deg",
                                (double)pitch_deg, (double)roll_deg);
            }
        }
        rb_display_flush(&disp);
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
