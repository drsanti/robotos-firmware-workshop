/*
 * 19-publish-subscribe — ROBOTOS Firmware Workshop (Level 5, Both)
 *
 * Demonstrates:
 *   1. Real ROBOTOS middleware node (rb_transport_serial_t + rb_node_t)
 *   2. Typed telemetry publication via rb_pub_t (msg_type 0x61) + rb_log()
 *   3. Subscribing to harmless host command (msg_type 0x80) via rb_sub_t
 *   4. Cooperative polling via rb_spin_once(&g_node)
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb.h"
#include "rb_serial.h"
#include "ui/display.h"
#include "ui/gfx.h"

typedef struct __attribute__((packed)) {
    uint32_t magic;     /* '1RBT' = 0x54425231 */
    uint32_t uptime_ms;
    float    metric;
    uint32_t free_heap;
    uint32_t cmd_count;
} workshop_telemetry_t;

static rb_serial_transport_t g_link;
static rb_node_t g_node;
static rb_pub_t  g_pub;
static rb_sub_t  g_cmd_sub;
static volatile uint32_t g_cmd_rx = 0;
static volatile uint8_t  g_led_on = 0;

static int on_host_cmd(rb_sub_t *sub, const uint8_t *payload, uint16_t len, void *user) {
    (void)sub;
    (void)user;
    if (len >= 1) {
        g_led_on = (payload[0] != 0) ? 1 : 0;
        g_cmd_rx++;
        if (bsp_caps() & BOARD_CAP_LED) {
            bsp_led_rgb(0, g_led_on ? 64 : 0, g_led_on ? 64 : 0);
        }
        rb_log(&g_node, "cmd.rx led=%u count=%lu", (unsigned)g_led_on, (unsigned long)g_cmd_rx);
    }
    return 0;
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    rb_transport_serial_init(&g_link);
    rb_node_init(&g_node, &(rb_node_cfg_t){
        .transport = &g_link.base,
        .name = "workshop_19_pubsub",
        .heartbeat_ms = 1000,
    });
    (void)rb_pub_init(&g_node, &g_pub, 0x61u);
    (void)rb_sub_init(&g_node, &g_cmd_sub, 0x80u, on_host_cmd, NULL);

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    int has_gfx = (disp && fb && rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) == 0);

    uint64_t last_pub_ns = 0;
    uint32_t seq = 0;
    while (1) {
        rb_spin_once(&g_node);
        uint64_t now = bsp_mono_ns();
        if ((now - last_pub_ns) >= 1000000000ULL) {
            last_pub_ns = now;
            seq++;
            float metric = (float)(seq % 100u);
            if (bsp_caps() & BOARD_CAP_IMU) {
                float a[3] = {0}, g[3] = {0};
                if (bsp_imu_read(a, g) == 0) metric = a[2];
            }
            workshop_telemetry_t pkt = {
                .magic = 0x54425231u,
                .uptime_ms = (uint32_t)(now / 1000000ULL),
                .metric = metric,
                .free_heap = (uint32_t)bsp_free_heap(),
                .cmd_count = g_cmd_rx,
            };
            (void)rb_publish(&g_pub, &pkt, sizeof(pkt));
            rb_log(&g_node, "telemetry seq=%lu val=%.2f cmd=%lu",
                   (unsigned long)seq, (double)metric, (unsigned long)g_cmd_rx);

            if (has_gfx) {
                uint16_t rx_bg = g_led_on ? RBGFX_RGB(28, 124, 62) : RBGFX_RGB(42, 46, 54);
                uint16_t tx_bg = RBGFX_RGB(20, 38, 64);
                uint16_t muted = RBGFX_RGB(130, 140, 155);
                rbgfx_fill(&gfx, RBGFX_BLACK);
                rbgfx_text(&gfx, 10, 4, "19 Pub/Sub Node", RBGFX_GRAY, RBGFX_BLACK);
                rbgfx_text(&gfx, 226, 4, "COBS  CRC16", muted, RBGFX_BLACK);

                rbgfx_fill_round_rect(&gfx, 8, 24, disp->res.width - 16, 86, 8, tx_bg);
                rbgfx_text_fmt(&gfx, 20, 34, RBGFX_CYAN, tx_bg,
                               "TX Telemetry (0x61)   seq=%lu", (unsigned long)seq);
                rbgfx_text_fmt(&gfx, 20, 58, RBGFX_WHITE, tx_bg,
                               "Metric: %+6.2f", (double)metric);
                rbgfx_text_fmt(&gfx, 20, 80, muted, tx_bg,
                               "Free Heap: %lu KB", bsp_free_heap() / 1024ul);

                rbgfx_fill_round_rect(&gfx, 8, 118, disp->res.width - 16, 86, 8, rx_bg);
                rbgfx_text_scaled(&gfx, 20, 130, g_led_on ? "RX CMD: LED ON" : "RX CMD: LED OFF",
                                  RBGFX_WHITE, rx_bg, 2);
                rbgfx_text_fmt(&gfx, 20, 174, RBGFX_WHITE, rx_bg,
                               "Host cmds received: %lu (topic 0x80)", (unsigned long)g_cmd_rx);

                rbgfx_text(&gfx, 14, 214, "tools/host_event_monitor.py", muted, RBGFX_BLACK);
                bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
            }
        }
        bsp_yield();
    }
}
