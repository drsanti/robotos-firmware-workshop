/*
 * 00-getting-started — Step 1: System Initialize & Board Info
 * Follow LABSHEET.md step by step (copy-paste each step into main.c).
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui_plain.h"

void app_main(void) {
    nvs_flash_init();
    bsp_init();
    ui_init();

    const char *board = bsp_hw_model();
    uint32_t caps = bsp_caps();

    ui_print(0, "=== 00 Getting Started ===");
    ui_print(1, "Step 1: System Ready");
    ui_print(2, "Board: %s", board);
    ui_print(3, "IMU:%d MIC:%d BTN:%d LED:%d",
             (caps & BOARD_CAP_IMU) ? 1 : 0,
             (caps & BOARD_CAP_MIC) ? 1 : 0,
             (caps & BOARD_CAP_BTN) ? 1 : 0,
             (caps & BOARD_CAP_LED) ? 1 : 0);

    printf("System Ready: board=%s caps=0x%lx\n", board, (unsigned long)caps);

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
