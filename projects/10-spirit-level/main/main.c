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
#include "ui/display.h"
#include "ui/gfx.h"

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    if (!disp || !fb || rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) != 0) {
        printf("Display init failed\n");
        return;
    }

    const int16_t cx = (int16_t)(disp->res.width / 2);
    const int16_t cy = 116;
    const int16_t outer_r = 86;
    const int16_t bub_r = 15;

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        rbgfx_fill(&gfx, RBGFX_BLACK);
        rbgfx_text_fmt(&gfx, 16, 110, RBGFX_RED, RBGFX_BLACK,
                       "No IMU on %s (flash to ws28p)", bsp_hw_model());
        bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        return;
    }

    float filt_ax = 0.0f, filt_ay = 0.0f;
    uint32_t tick = 0;
    while (1) {
        float acc[3] = {0}, gyro[3] = {0};
        if (bsp_imu_read(acc, gyro) == 0) {
            filt_ax = filt_ax * 0.7f + acc[0] * 0.3f;
            filt_ay = filt_ay * 0.7f + acc[1] * 0.3f;

            float roll_deg  = atan2f(acc[1], acc[2]) * 57.29578f;
            float pitch_deg = atan2f(-acc[0], sqrtf(acc[1] * acc[1] + acc[2] * acc[2])) * 57.29578f;

            float dx = -filt_ax * 14.0f;
            float dy = filt_ay * 14.0f;
            float dist = sqrtf(dx * dx + dy * dy);
            float max_r = (float)(outer_r - bub_r - 6);
            if (dist > max_r && dist > 0.001f) {
                dx = dx * (max_r / dist);
                dy = dy * (max_r / dist);
                dist = max_r;
            }
            int16_t bx = (int16_t)(cx + (int16_t)dx);
            int16_t by = (int16_t)(cy + (int16_t)dy);

            uint16_t bub_col = (dist < 10.0f) ? RBGFX_GREEN
                             : ((dist < 38.0f) ? RBGFX_CYAN : RBGFX_RGB(240, 120, 40));

            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_text(&gfx, 10, 4, "10 Spirit Level", RBGFX_GRAY, RBGFX_BLACK);

            /* Large bullseye circle */
            rbgfx_fill_circle(&gfx, cx, cy, outer_r - 4, RBGFX_RGB(16, 22, 32));
            rbgfx_fill_arc(&gfx, cx, cy, outer_r, outer_r - 4, 0, 360, RBGFX_RGB(56, 112, 176));
            rbgfx_fill_arc(&gfx, cx, cy, 50, 48, 0, 360, RBGFX_RGB(42, 52, 68));
            rbgfx_fill_arc(&gfx, cx, cy, 20, 18, 0, 360,
                           (dist < 10.0f) ? RBGFX_GREEN : RBGFX_RGB(70, 82, 100));
            rbgfx_hline(&gfx, (int16_t)(cx - outer_r + 6), cy, (uint16_t)(2 * (outer_r - 6)),
                        RBGFX_RGB(44, 54, 68));
            rbgfx_vline(&gfx, cx, (int16_t)(cy - outer_r + 6), (uint16_t)(2 * (outer_r - 6)),
                        RBGFX_RGB(44, 54, 68));

            /* Prominent air bubble */
            rbgfx_fill_circle(&gfx, bx, by, bub_r, bub_col);
            rbgfx_fill_circle(&gfx, (int16_t)(bx - 5), (int16_t)(by - 5), 4, RBGFX_WHITE);

            uint16_t muted = RBGFX_RGB(120, 128, 140);
            rbgfx_text_fmt(&gfx, 6, 56, RBGFX_GRAY, RBGFX_BLACK, "ACC");
            rbgfx_text_fmt(&gfx, 6, 74, muted, RBGFX_BLACK, "X%+5.1f", (double)acc[0]);
            rbgfx_text_fmt(&gfx, 6, 92, muted, RBGFX_BLACK, "Y%+5.1f", (double)acc[1]);
            rbgfx_text_fmt(&gfx, 6, 110, muted, RBGFX_BLACK, "Z%+5.1f", (double)acc[2]);

            rbgfx_text_fmt(&gfx, 260, 56, RBGFX_GRAY, RBGFX_BLACK, "GYRO");
            rbgfx_text_fmt(&gfx, 260, 74, muted, RBGFX_BLACK, "X%+5.1f", (double)gyro[0]);
            rbgfx_text_fmt(&gfx, 260, 92, muted, RBGFX_BLACK, "Y%+5.1f", (double)gyro[1]);
            rbgfx_text_fmt(&gfx, 260, 110, muted, RBGFX_BLACK, "Z%+5.1f", (double)gyro[2]);

            rbgfx_text_fmt(&gfx, 64, 214, RBGFX_GRAY, RBGFX_BLACK,
                           "Pitch:%+5.1f  Roll:%+5.1f deg", (double)pitch_deg, (double)roll_deg);

            bsp_display_lock();
            rbgfx_flush(&gfx);
            bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(25));
    }
}
