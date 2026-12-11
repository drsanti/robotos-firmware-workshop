/*
 * 03-button-input — ROBOTOS Firmware Workshop (Level 1)
 *
 * Demonstrates:
 *   1. Checking BOARD_CAP_BTN and reading bsp_buttons()
 *   2. Software debouncing (30 ms stability window)
 *   3. Rising/falling edge detection and event counting
 *   4. Touch-button fallback on boards without physical user buttons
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

    const uint32_t caps = bsp_caps();
    const int has_btn = (caps & BOARD_CAP_BTN) != 0;

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    int has_gfx = (disp && fb && rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) == 0);

    uint32_t raw_prev = 0, debounced = 0;
    uint64_t last_change_ns = bsp_mono_ns();
    uint32_t press_count = 0;
    uint32_t release_count = 0;
    int touch_prev = 0;

    printf("03-button-input started (board=%s, BOARD_CAP_BTN=%d)\n",
           bsp_hw_model(), has_btn);

    int dirty = 1;
    while (1) {
        uint64_t now = bsp_mono_ns();
        uint32_t raw = has_btn ? bsp_buttons() : 0u;

        /* Also mirror touch press on the bottom button zone for boards without buttons */
        bsp_touch_sample_t ts = {0};
        if (bsp_touch_read(&ts) == 0 && ts.n > 0 && ts.pts[0].event != 1) {
            if (!touch_prev) {
                touch_prev = 1;
                press_count++;
                dirty = 1;
                printf("TOUCH_BTN PRESSED count=%lu\n", (unsigned long)press_count);
            }
        } else if (touch_prev) {
            touch_prev = 0;
            release_count++;
            dirty = 1;
            printf("TOUCH_BTN RELEASED count=%lu\n", (unsigned long)release_count);
        }

        if (raw != raw_prev) {
            raw_prev = raw;
            last_change_ns = now;
        } else if ((now - last_change_ns) >= 30000000ULL && raw != debounced) {
            uint32_t prev = debounced;
            debounced = raw;
            if ((debounced & ~prev) != 0u) {
                press_count++;
                printf("BTN PRESSED mask=0x%lx count=%lu\n",
                       (unsigned long)debounced, (unsigned long)press_count);
            }
            if ((prev & ~debounced) != 0u) {
                release_count++;
                printf("BTN RELEASED mask=0x%lx count=%lu\n",
                       (unsigned long)debounced, (unsigned long)release_count);
            }
            dirty = 1;
        }

        if (caps & BOARD_CAP_LED) {
            int active = (debounced != 0u) || touch_prev;
            bsp_led_rgb(active ? 0 : 8, active ? 64 : 8, active ? 32 : 8);
        }

        if (has_gfx && dirty) {
            dirty = 0;
            int active = (debounced != 0u) || touch_prev;
            uint16_t mini_bg = RBGFX_RGB(22, 28, 38);
            uint16_t muted   = RBGFX_RGB(130, 140, 155);
            uint16_t hero_bg = active ? RBGFX_RGB(34, 148, 70) : RBGFX_RGB(32, 38, 50);

            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_text(&gfx, 10, 4, "03 Button Input", RBGFX_GRAY, RBGFX_BLACK);
            rbgfx_text(&gfx, 208, 4, "30ms DEBOUNCE", muted, RBGFX_BLACK);
            rbgfx_hline(&gfx, 8, 20, disp->res.width - 16, RBGFX_RGB(34, 42, 56));

            /* Hero State Card */
            rbgfx_fill_round_rect(&gfx, 8, 26, disp->res.width - 16, 72, 8, hero_bg);
            rbgfx_text_scaled(&gfx, active ? 104 : 96, 36, active ? "PRESSED" : "RELEASED",
                              RBGFX_WHITE, hero_bg, 2);
            rbgfx_text_fmt(&gfx, 20, 74, active ? RBGFX_WHITE : RBGFX_CYAN, hero_bg,
                           "Board: %s   Source: %s", bsp_hw_model(), has_btn ? "HW BTN" : "TOUCH");

            /* Two Stat Cards */
            rbgfx_fill_round_rect(&gfx, 8, 106, 148, 86, 6, mini_bg);
            rbgfx_fill_rect(&gfx, 12, 106, 140, 3, RBGFX_CYAN);
            rbgfx_text(&gfx, 18, 116, "PRESS EDGES", muted, mini_bg);
            char pbuf[16];
            snprintf(pbuf, sizeof(pbuf), "%lu", (unsigned long)press_count);
            rbgfx_text_scaled(&gfx, 18, 142, pbuf, RBGFX_WHITE, mini_bg, 2);

            rbgfx_fill_round_rect(&gfx, 164, 106, 148, 86, 6, mini_bg);
            rbgfx_fill_rect(&gfx, 168, 106, 140, 3, RBGFX_YELLOW);
            rbgfx_text(&gfx, 174, 116, "RELEASE EDGES", muted, mini_bg);
            char rbuf[16];
            snprintf(rbuf, sizeof(rbuf), "%lu", (unsigned long)release_count);
            rbgfx_text_scaled(&gfx, 174, 142, rbuf, RBGFX_WHITE, mini_bg, 2);

            rbgfx_text(&gfx, 12, 208,
                       has_btn ? "Press board button or tap screen" : "Tap screen to test input",
                       muted, RBGFX_BLACK);

            bsp_display_lock();
            rbgfx_flush(&gfx);
            bsp_display_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
