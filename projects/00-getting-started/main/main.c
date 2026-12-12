/*
#include "header.h"

void app_main(void) {
  nvs_flash_init();
  bsp_init();
  ui_init();

  const char *board = bsp_hw_model();
  uint32_t caps = bsp_caps();

  ui_print(0, "=== 00 Getting Started ===");
  ui_print(1, "Step 1: System Ready");
  ui_print(2, "Board: %s", board);
  ui_print(3, "IMU:%d MIC:%d BTN:%d LED:%d", (caps & BOARD_CAP_IMU) ? 1 : 0,
           (caps & BOARD_CAP_MIC) ? 1 : 0, (caps & BOARD_CAP_BTN) ? 1 : 0,
           (caps & BOARD_CAP_LED) ? 1 : 0);

  printf("System Ready: board=%s caps=0x%lx\n", board, (unsigned long)caps);

  while (1) {
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
*/

#include "header.h"

void app_main(void) {
  nvs_flash_init();
  bsp_init();
  ui_init();

  ui_print(0, "=== Step 2: Actuator (LED) ===");
  uint32_t tick = 0;

  while (1) {
    int phase = (int)(tick % 3);
    uint8_t r = (phase == 0) ? 40 : 0;
    uint8_t g = (phase == 1) ? 40 : 0;
    uint8_t b = (phase == 2) ? 40 : 0;

    if (bsp_caps() & BOARD_CAP_LED) {
      bsp_led_rgb(r, g, b);
    }

    ui_print(2, "Tick : %lu", (unsigned long)tick);
    ui_print(3, "Color: R=%3u G=%3u B=%3u", r, g, b);
    printf("LED tick=%lu rgb=(%u,%u,%u)\n", (unsigned long)tick, r, g, b);

    tick++;
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
