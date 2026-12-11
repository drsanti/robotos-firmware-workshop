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
        uint16_t card_bg = RBGFX_RGB(16, 22, 32);
        uint16_t muted   = RBGFX_RGB(130, 140, 155);
        rbgfx_fill(&gfx, RBGFX_BLACK);
        rbgfx_text(&gfx, 10, 4, "01 Hello Display", RBGFX_GRAY, RBGFX_BLACK);
        rbgfx_text(&gfx, 238, 4, "BSP + SDK", muted, RBGFX_BLACK);
        rbgfx_hline(&gfx, 8, 20, disp->res.width - 16, RBGFX_RGB(34, 42, 56));

        /* System info card */
        rbgfx_fill_round_rect(&gfx, 8, 26, disp->res.width - 16, 78, 8, card_bg);
        rbgfx_fill_rect(&gfx, 12, 26, disp->res.width - 24, 3, RBGFX_CYAN);
        rbgfx_text_fmt(&gfx, 18, 36, RBGFX_CYAN, card_bg, "Board   : %s", board);
        rbgfx_text_fmt(&gfx, 18, 56, RBGFX_WHITE, card_bg, "Firmware: %s", fw_ver);
        rbgfx_text_fmt(&gfx, 18, 76, RBGFX_WHITE, card_bg, "AI SDK  : %s", ai_ver);

        /* Capability pills */
        const char *cap_names[4] = { "IMU", "MIC", "LED", "BTN" };
        const uint32_t cap_bits[4] = { BOARD_CAP_IMU, BOARD_CAP_MIC, BOARD_CAP_LED, BOARD_CAP_BTN };
        for (int i = 0; i < 4; i++) {
            int on = (caps & cap_bits[i]) != 0;
            uint16_t px = (uint16_t)(8 + i * 77);
            uint16_t pbg = on ? RBGFX_RGB(22, 64, 44) : RBGFX_RGB(26, 30, 38);
            uint16_t pfg = on ? RBGFX_GREEN : muted;
            rbgfx_fill_round_rect(&gfx, px, 112, 72, 28, 6, pbg);
            rbgfx_text(&gfx, (int16_t)(px + 22), 119, cap_names[i], pfg, pbg);
        }

        bsp_display_lock();
        rbgfx_flush(&gfx);
        bsp_display_unlock();
    }

    uint32_t tick = 0;
    while (1) {
        uint8_t phase = (uint8_t)(tick % 3u);
        if (caps & BOARD_CAP_LED) {
            bsp_led_rgb(phase == 0 ? 32 : 0, phase == 1 ? 32 : 0, phase == 2 ? 32 : 0);
        }
        if (has_gfx) {
            uint16_t mini_bg = RBGFX_RGB(22, 28, 38);
            uint16_t muted   = RBGFX_RGB(130, 140, 155);
            uint16_t led_col = (phase == 0) ? RBGFX_RED : ((phase == 1) ? RBGFX_GREEN : RBGFX_BLUE);

            /* Left card: Uptime + Heartbeat LED */
            rbgfx_fill_round_rect(&gfx, 8, 148, 148, 84, 6, mini_bg);
            rbgfx_fill_rect(&gfx, 12, 148, 140, 3, RBGFX_GREEN);
            rbgfx_text(&gfx, 18, 158, "UPTIME", muted, mini_bg);
            rbgfx_text_scaled(&gfx, 18, 176, "", RBGFX_WHITE, mini_bg, 2);
            char up_buf[16];
            snprintf(up_buf, sizeof(up_buf), "%lus", (unsigned long)tick);
            rbgfx_text_scaled(&gfx, 18, 178, up_buf, RBGFX_WHITE, mini_bg, 2);
            rbgfx_text(&gfx, 18, 212, "LED", muted, mini_bg);
            rbgfx_fill_circle(&gfx, 60, 218, 6, led_col);

            /* Right card: Free Heap */
            rbgfx_fill_round_rect(&gfx, 164, 148, 148, 84, 6, mini_bg);
            rbgfx_fill_rect(&gfx, 168, 148, 140, 3, RBGFX_YELLOW);
            rbgfx_text(&gfx, 174, 158, "FREE HEAP", muted, mini_bg);
            char hp_buf[16];
            snprintf(hp_buf, sizeof(hp_buf), "%luKB", bsp_free_heap() / 1024ul);
            rbgfx_text_scaled(&gfx, 174, 178, hp_buf, RBGFX_WHITE, mini_bg, 2);
            rbgfx_text(&gfx, 174, 212, "PSRAM OK", RBGFX_CYAN, mini_bg);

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
