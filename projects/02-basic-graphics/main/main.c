/*
 * 02-basic-graphics — ROBOTOS Firmware Workshop (Level 1)
 *
 * Demonstrates:
 *   1. Display coordinate space (origin top-left, landscape 320x240)
 *   2. RGB565 color macro RBGFX_RGB(r, g, b)
 *   3. Lines, rectangles, rounded rectangles, circles, and annular arcs
 *   4. Dirty-region tracking with rbgfx_flush()
 */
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
        printf("Display initialization failed.\n");
        return;
    }

    const uint16_t w = disp->res.width;
    const uint16_t h = disp->res.height;
    const uint16_t bg = RBGFX_RGB(12, 16, 24);

    rbgfx_fill(&gfx, bg);

    /* Subtle 40 px coordinate grid */
    for (int16_t x = 0; x < (int16_t)w; x += 40) {
        rbgfx_vline(&gfx, x, 0, h, RBGFX_RGB(26, 34, 48));
    }
    for (int16_t y = 0; y < (int16_t)h; y += 40) {
        rbgfx_hline(&gfx, 0, y, w, RBGFX_RGB(26, 34, 48));
    }

    /* Compact header bar */
    rbgfx_text(&gfx, 10, 4, "02 Basic Graphics", RBGFX_GRAY, bg);
    rbgfx_text(&gfx, 222, 4, "320x240 565", RBGFX_RGB(120, 130, 145), bg);
    rbgfx_hline(&gfx, 8, 22, w - 16, RBGFX_RGB(34, 44, 62));

    /* Geometric primitives */
    rbgfx_fill_rect(&gfx, 16, 38, 72, 60, RBGFX_RED);
    rbgfx_text(&gfx, 32, 104, "Rect", RBGFX_WHITE, bg);

    rbgfx_fill_round_rect(&gfx, 114, 38, 86, 60, 12, RBGFX_GREEN);
    rbgfx_text(&gfx, 136, 104, "Round", RBGFX_WHITE, bg);

    rbgfx_fill_circle(&gfx, 256, 68, 30, RBGFX_CYAN);
    rbgfx_text(&gfx, 232, 104, "Circle", RBGFX_WHITE, bg);

    /* Thick lines */
    rbgfx_line(&gfx, 18, 136, 126, 206, 4, RBGFX_YELLOW);
    rbgfx_line(&gfx, 126, 136, 18, 206, 2, RBGFX_MAGENTA);
    rbgfx_text(&gfx, 46, 216, "Lines", RBGFX_WHITE, bg);

    /* Annular arc (gauge ring primitive) */
    rbgfx_fill_arc(&gfx, 234, 174, 42, 26, -135, 270, RBGFX_RGB(48, 56, 72));
    rbgfx_fill_arc(&gfx, 234, 174, 42, 26, -135, 195, RBGFX_RGB(255, 168, 36));
    rbgfx_text(&gfx, 220, 218, "Arc", RBGFX_WHITE, bg);

    bsp_display_lock();
    rbgfx_flush(&gfx);
    bsp_display_unlock();

    printf("02-basic-graphics rendered on %ux%u RGB565 framebuffer.\n",
           (unsigned)w, (unsigned)h);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
