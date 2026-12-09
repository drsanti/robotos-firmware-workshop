/*
 * 06-touch-input — ROBOTOS Firmware Workshop (Level 2)
 *
 * Demonstrates:
 *   1. Polling capacitive touch via bsp_touch_read(&smp)
 *   2. Reading contact count, coordinates (x, y), and raw event (down/up/contact)
 *   3. Rendering live crosshair & trail on the RGB565 framebuffer
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui/display.h"
#include "ui/gfx.h"

static const char *event_name(uint8_t ev) {
    if (ev == 0) return "DOWN   ";
    if (ev == 1) return "UP     ";
    return "CONTACT";
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    if (!disp || !fb || rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) != 0) {
        printf("Display initialization failed.\n");
        return;
    }

    const uint16_t w = disp->res.width;
    const uint16_t h = disp->res.height;
    rbgfx_fill(&gfx, RBGFX_BLACK);
    rbgfx_fill_round_rect(&gfx, 8, 8, w - 16, 34, 6, RBGFX_RGB(28, 56, 94));
    rbgfx_text_scaled(&gfx, 16, 15, "06 Touch Input", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
    rbgfx_text(&gfx, 14, 48, "Touch anywhere to draw & inspect X/Y", RBGFX_GRAY, RBGFX_BLACK);
    bsp_display_lock();
    rbgfx_flush(&gfx);
    bsp_display_unlock();

    int16_t prev_x = -1, prev_y = -1;
    int was_down = 0;

    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            int down = (smp.n > 0 && smp.pts[0].event != 1);
            if (down) {
                int16_t x = smp.pts[0].x;
                int16_t y = smp.pts[0].y;
                if (y > 68) {
                    if (prev_x >= 0 && prev_y > 68) {
                        rbgfx_line(&gfx, prev_x, prev_y, x, y, 3, RBGFX_CYAN);
                    } else {
                        rbgfx_fill_circle(&gfx, x, y, 4, RBGFX_YELLOW);
                    }
                    prev_x = x;
                    prev_y = y;
                }
                rbgfx_fill_rect(&gfx, 10, 48, w - 20, 18, RBGFX_BLACK);
                rbgfx_text_fmt(&gfx, 12, 48, RBGFX_GREEN, RBGFX_BLACK,
                               "PT0 x=%3d y=%3d ev=%s n=%u",
                               (int)x, (int)y, event_name(smp.pts[0].event), (unsigned)smp.n);
                if (!was_down) {
                    printf("TOUCH DOWN x=%d y=%d\n", (int)x, (int)y);
                }
                was_down = 1;
                bsp_display_lock();
                rbgfx_flush(&gfx);
                bsp_display_unlock();
            } else if (was_down) {
                was_down = 0;
                prev_x = -1;
                prev_y = -1;
                rbgfx_fill_rect(&gfx, 10, 48, w - 20, 18, RBGFX_BLACK);
                rbgfx_text(&gfx, 12, 48, "RELEASED (touch again to draw)", RBGFX_YELLOW, RBGFX_BLACK);
                printf("TOUCH RELEASE\n");
                bsp_display_lock();
                rbgfx_flush(&gfx);
                bsp_display_unlock();
            }
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}
