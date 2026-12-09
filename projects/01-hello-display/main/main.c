/*
 * 01-hello-display — ROBOTOS Firmware Workshop (Level 1)
 *
 * Demonstrates:
 *   1. Board initialization via bsp_init()
 *   2. Runtime capability discovery via bsp_hw_model() and bsp_caps()
 *   3. Firmware & AI SDK version reporting
 *   4. PSRAM RGB565 framebuffer rendering via rbgfx_*
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb_version.h"
#include "robotos_sdk.h"
#include "ui/display.h"
#include "ui/gfx.h"

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    const char *board = bsp_hw_model();
    uint32_t caps = bsp_caps();
    const char *fw_ver = rb_fw_version();
    const char *ai_ver = rb_sdk_version();

    printf("=== ROBOTOS 01-hello-display ===\n");
    printf("Board: %s | FW: %s | AI SDK: %s | ABI: 0x%08lx\n",
           board, fw_ver, ai_ver, (unsigned long)RB_SDK_ABI_VERSION);
    printf("Caps: LED=%d MIC=%d IMU=%d RTC=%d BATT=%d BTN=%d\n",
           (caps & BOARD_CAP_LED) ? 1 : 0,
           (caps & BOARD_CAP_MIC) ? 1 : 0,
           (caps & BOARD_CAP_IMU) ? 1 : 0,
           (caps & BOARD_CAP_RTC) ? 1 : 0,
           (caps & BOARD_CAP_BATT) ? 1 : 0,
           (caps & BOARD_CAP_BTN) ? 1 : 0);

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    int has_gfx = (disp && fb && rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) == 0);

    if (has_gfx) {
        rbgfx_fill(&gfx, RBGFX_BLACK);
        rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 44, 6, RBGFX_RGB(18, 48, 82));
        rbgfx_text_scaled(&gfx, 18, 16, "Hello ROBOTOS!", RBGFX_CYAN, RBGFX_RGB(18, 48, 82), 2);

        rbgfx_text_fmt(&gfx, 12, 68, RBGFX_WHITE, RBGFX_BLACK, "Board   : %s", board);
        rbgfx_text_fmt(&gfx, 12, 88, RBGFX_WHITE, RBGFX_BLACK, "Firmware: %s", fw_ver);
        rbgfx_text_fmt(&gfx, 12, 108, RBGFX_WHITE, RBGFX_BLACK, "AI SDK  : %s", ai_ver);
        rbgfx_text_fmt(&gfx, 12, 128, RBGFX_YELLOW, RBGFX_BLACK,
                       "Caps    : %s%s%s%s",
                       (caps & BOARD_CAP_IMU) ? "IMU " : "",
                       (caps & BOARD_CAP_MIC) ? "MIC " : "",
                       (caps & BOARD_CAP_LED) ? "LED " : "",
                       (caps & BOARD_CAP_BTN) ? "BTN" : "");
        bsp_display_lock();
        rbgfx_flush(&gfx);
        bsp_display_unlock();
    }

    uint32_t tick = 0;
    while (1) {
        if (caps & BOARD_CAP_LED) {
            uint8_t phase = (uint8_t)(tick % 3u);
            bsp_led_rgb(phase == 0 ? 32 : 0, phase == 1 ? 32 : 0, phase == 2 ? 32 : 0);
        }
        if (has_gfx) {
            rbgfx_fill_rect(&gfx, 12, 168, 296, 40, RBGFX_BLACK);
            rbgfx_text_fmt(&gfx, 12, 168, RBGFX_GREEN, RBGFX_BLACK,
                           "Uptime  : %lu s", (unsigned long)tick);
            rbgfx_text_fmt(&gfx, 12, 188, RBGFX_GRAY, RBGFX_BLACK,
                           "Heap    : %lu bytes", bsp_free_heap());
            bsp_display_lock();
            rbgfx_flush(&gfx);
            bsp_display_unlock();
        }
        printf("HELLO board=%s uptime=%lus heap=%lu\n",
               board, (unsigned long)tick, bsp_free_heap());
        tick++;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
