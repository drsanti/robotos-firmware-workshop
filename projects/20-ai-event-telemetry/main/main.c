/*
 * 20-ai-event-telemetry — ROBOTOS Firmware Workshop (Level 5, Both)
 *
 * Demonstrates:
 *   1. Capability-aware on-device AI via rb_ai_service_t (WS28P IMU or ES3C28P Speech)
 *   2. Publishing canonical protobuf robotos.envelope.v1.Envelope +
 *      robotos.ai.v1.ClassificationEvent on RSP_MSG_ML_EVENT (0x2E)
 *   3. Framed middleware logs (rb_log) + USB-Serial/JTAG link decoded by tools/host_event_monitor.py
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "protocol.h"
#include "rb.h"
#include "rb_serial.h"
#include "robotos_ai.h"
#include "robotos_ai_proto.h"
#include "robotos_ai_service.h"
#include "robotos_sdk.h"
#include "trained_imu_model.h"
#include "ui/display.h"
#include "ui/gfx.h"

static rb_serial_transport_t g_link;
static rb_node_t g_node;
static rb_pub_t  g_ai_pub;
static rb_ai_service_t *g_svc = NULL;
static volatile uint32_t g_pub_cnt = 0;
static volatile uint8_t  g_last_idx = 0;
static volatile float    g_last_score = 0.0f;
static char g_last_lbl[32] = "-";

static uint16_t color_for_event(const char *lbl, uint8_t idx) {
    if (!lbl || strcmp(lbl, "-") == 0 || strcmp(lbl, "idle") == 0 ||
        strcmp(lbl, "background") == 0 || strcmp(lbl, "unknown") == 0) {
        return RBGFX_RGB(64, 68, 78);
    }
    if (strcmp(lbl, "red") == 0 || strcmp(lbl, "stop") == 0 || strcmp(lbl, "shake") == 0) {
        return RBGFX_RGB(190, 44, 44);
    }
    if (strcmp(lbl, "green") == 0 || strcmp(lbl, "start") == 0 || strcmp(lbl, "lift") == 0) {
        return RBGFX_RGB(34, 148, 70);
    }
    if (strcmp(lbl, "blue") == 0 || strcmp(lbl, "next") == 0 || strcmp(lbl, "circle") == 0) {
        return RBGFX_RGB(38, 112, 210);
    }
    static const uint16_t k_palette[4] = {
        RBGFX_RGB(190, 128, 24), RBGFX_RGB(150, 56, 178),
        RBGFX_RGB(24, 148, 158), RBGFX_RGB(186, 78, 118),
    };
    return k_palette[idx & 3u];
}

static void on_ai_publish(const rb_ai_event_t *ev, void *user) {
    (void)user;
    uint8_t env_buf[384];
    size_t env_len = 0;
    if (rb_ai_proto_encode_envelope(ev, bsp_hw_model(), env_buf, sizeof(env_buf), &env_len) == ESP_OK &&
        env_len > 0u) {
        (void)rb_publish(&g_ai_pub, env_buf, (uint16_t)env_len);
        g_pub_cnt++;
    }
    g_last_idx = ev->tensor_index;
    g_last_score = ev->score;
    snprintf(g_last_lbl, sizeof(g_last_lbl), "%s", ev->class_name);
    rb_log(&g_node, "ai.event %s idx=%u score=%.2f infer=%luus",
           ev->class_name, (unsigned)ev->tensor_index,
           (double)ev->score, (unsigned long)ev->infer_us);
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();
    const uint32_t caps = bsp_caps();
    const int use_imu = (caps & BOARD_CAP_IMU) != 0;
    const int use_mic = (!use_imu) && ((caps & BOARD_CAP_MIC) != 0);

    rb_transport_serial_init(&g_link);
    rb_node_init(&g_node, &(rb_node_cfg_t){
        .transport = &g_link.base,
        .name = "workshop_20_ai_telem",
        .heartbeat_ms = 1000,
    });
    (void)rb_pub_init(&g_node, &g_ai_pub, RSP_MSG_ML_EVENT);

    if (use_imu) {
        rb_ai_model_package_t fallback = {
            .struct_size = sizeof(fallback), .format_version = 1,
            .model_id = "imu-gesture-4c", .model_version = "1.0.0",
            .verify_digest = true, .modality = RB_AI_MODALITY_IMU,
            .feature_profile = RB_IMU_FEATURES_ID,
            .model_bytes = k_trained_imu_4c_tflite, .model_size = sizeof(k_trained_imu_4c_tflite),
            .arena_required_bytes = 64u * 1024u,
            .sample_rate_hz = 50, .window_samples = 100, .hop_ms = 200,
            .smoothing_window = 1, .default_threshold = 0.55f, .class_count = 4,
            .classes = {
                { .tensor_index = 0, .class_id = "idle",   .name = "idle",   .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY },
                { .tensor_index = 1, .class_id = "shake",  .name = "shake",  .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 },
                { .tensor_index = 2, .class_id = "circle", .name = "circle", .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 },
                { .tensor_index = 3, .class_id = "lift",   .name = "lift",   .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 },
            },
        };
        memcpy(fallback.digest_sha256, k_trained_imu_4c_sha256, RB_AI_SHA256_BYTES);

        rb_ai_service_config_t cfg = {
            .struct_size = sizeof(cfg),
            .modality = RB_AI_MODALITY_IMU,
            .arena_bytes = 64u * 1024u,
            .auto_fallback_embedded = true,
            .fallback_pkg = &fallback,
        };
        rb_ai_sub_t *sub = NULL;
        if (rb_ai_service_create(&cfg, &g_svc) != ESP_OK ||
            rb_ai_service_load_partition(g_svc, "tflm_models") != ESP_OK ||
            rb_ai_on_result(rb_ai_service_get_ai(g_svc), on_ai_publish, NULL, &sub) != ESP_OK ||
            rb_ai_service_start(g_svc) != ESP_OK) {
            return;
        }
    } else if (use_mic) {
        rb_ai_service_config_t cfg = {
            .struct_size = sizeof(cfg),
            .modality = RB_AI_MODALITY_KWS,
            .mic_gain_pct = 75,
        };
        rb_ai_sub_t *sub = NULL;
        if (rb_ai_service_create(&cfg, &g_svc) != ESP_OK ||
            rb_ai_on_result(rb_ai_service_get_ai(g_svc), on_ai_publish, NULL, &sub) != ESP_OK ||
            rb_ai_service_start(g_svc) != ESP_OK) {
            return;
        }
    }

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    int has_gfx = (disp && fb && rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) == 0);

    uint32_t tick = 0;
    while (1) {
        rb_spin_once(&g_node);
        if (has_gfx && (tick % 10u) == 0u) {
            uint16_t badge = color_for_event(g_last_lbl, g_last_idx);
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
            rbgfx_text_scaled(&gfx, 12, 15, "20 AI Telemetry", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
            rbgfx_text_fmt(&gfx, 14, 52, RBGFX_CYAN, RBGFX_BLACK, "Board: %s (%s)",
                           bsp_hw_model(), use_imu ? "IMU" : (use_mic ? "MIC" : "NONE"));
            rbgfx_fill_round_rect(&gfx, 14, 76, disp->res.width - 28, 44, 8, badge);
            char ev_txt[48];
            snprintf(ev_txt, sizeof(ev_txt), "%s (%.0f%%)", g_last_lbl, (double)(g_last_score * 100.0f));
            rbgfx_text_scaled(&gfx, 24, 90, ev_txt, RBGFX_WHITE, badge, 2);
            rbgfx_text_fmt(&gfx, 14, 134, RBGFX_WHITE, RBGFX_BLACK, "Published : %lu (0x2E)", (unsigned long)g_pub_cnt);
            rbgfx_text(&gfx, 14, 164, "Decode with tools/host_event_monitor.py", RBGFX_GRAY, RBGFX_BLACK);
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
