/*
 * 20-ai-event-telemetry — ROBOTOS Firmware Workshop (Level 5, Both)
 *
 * Demonstrates:
 *   1. Capability-aware on-device AI (WS28P IMU or ES3C28P Speech)
 *   2. Publishing canonical typed AI event packets ('RBAE' on msg_type 0x70)
 *   3. Framed middleware logs (rb_log) decoded by tools/host_event_monitor.py
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb.h"
#include "rb_serial.h"
#include "robotos_ai.h"
#include "robotos_sdk.h"
#include "robotos_speech.h"
#include "imu_demo_models.h"
#include "ui/display.h"
#include "ui/gfx.h"

__attribute__((aligned(16))) static uint8_t g_arena[24 * 1024];

typedef struct __attribute__((packed)) {
    uint32_t magic;       /* 'RBAE' = 0x45414252 */
    uint8_t  tensor_index;
    uint8_t  kind;
    uint8_t  modality;
    uint8_t  reserved;
    float    score;
    uint32_t infer_us;
    char     class_name[24];
} rb_ai_wire_event_t;

static rb_serial_transport_t g_link;
static rb_node_t g_node;
static rb_pub_t  g_ai_pub;
static rb_ai_t  *g_ai = NULL;
static rb_mic_t  g_mic;
static volatile uint32_t g_pub_cnt = 0;
static char g_last_lbl[32] = "-";

static void on_speech_scores(void *user, const float *scores, uint8_t class_count,
                             uint16_t class_id, const char *label,
                             uint32_t invoke_ms, uint8_t alert) {
    (void)user; (void)class_id; (void)label; (void)alert;
    if (g_ai && scores && class_count > 0) {
        (void)rb_ai_feed_scores(g_ai, bsp_mono_ns(), RB_AI_CLOCK_MONOTONIC_NS,
                                scores, class_count, 0u, invoke_ms * 1000u, true);
    }
}

static void on_ai_publish(const rb_ai_event_t *ev, void *user) {
    (void)user;
    rb_ai_wire_event_t pkt = {
        .magic = 0x45414252u,
        .tensor_index = ev->tensor_index,
        .kind = (uint8_t)ev->kind,
        .modality = (uint8_t)ev->modality,
        .score = ev->score,
        .infer_us = ev->infer_us,
    };
    snprintf(pkt.class_name, sizeof(pkt.class_name), "%.23s", ev->class_name);
    snprintf(g_last_lbl, sizeof(g_last_lbl), "%s", ev->class_name);
    (void)rb_publish(&g_ai_pub, &pkt, sizeof(pkt));
    rb_log(&g_node, "ai.event %s idx=%u score=%.2f infer=%luus",
           ev->class_name, (unsigned)ev->tensor_index,
           (double)ev->score, (unsigned long)ev->infer_us);
    g_pub_cnt++;
}

static void imu_acq_task(void *arg) {
    (void)arg;
    static rb_imu_sample_t ring_buf[128], win[100];
    rb_imu_ring_t ring;
    (void)rb_imu_ring_init(&ring, ring_buf, 128, 100000000ULL);
    uint32_t tick = 0;
    TickType_t last_wake = xTaskGetTickCount();
    while (1) {
        float a[3] = {0}, g[3] = {0};
        if (bsp_imu_read(a, g) == 0) {
            rb_imu_sample_t s = { bsp_mono_ns(), { a[0], a[1], a[2], g[0], g[1], g[2] } };
            (void)rb_imu_ring_push(&ring, &s);
        }
        if ((tick % 10u) == 0u && g_ai) {
            size_t cnt = 0;
            if (rb_imu_ring_snapshot(&ring, bsp_mono_ns(), win, 100, &cnt) == ESP_OK && cnt == 100) {
                (void)rb_ai_feed_imu(g_ai, win, cnt);
            }
        }
        tick++;
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(20));
    }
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
    (void)rb_pub_init(&g_node, &g_ai_pub, 0x70u);

    if (use_imu) {
        rb_ai_model_package_t pkg = {
            .struct_size = sizeof(pkg), .format_version = 1,
            .model_id = "telem-imu-3c", .model_version = "1.0.0",
            .verify_digest = true, .modality = RB_AI_MODALITY_IMU,
            .feature_profile = RB_IMU_FEATURES_ID,
            .model_bytes = k_imu_model_3c_tflite, .model_size = sizeof(k_imu_model_3c_tflite),
            .arena_required_bytes = sizeof(g_arena),
            .sample_rate_hz = 50, .window_samples = 100, .hop_ms = 200,
            .smoothing_window = 1, .default_threshold = 0.55f, .class_count = 3,
            .classes = {
                { .tensor_index = 0, .class_id = "idle",   .name = "idle",   .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY },
                { .tensor_index = 1, .class_id = "rotate", .name = "rotate", .role = RB_AI_ROLE_ACTIVITY,   .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.55f, .cooldown_ms = 400 },
                { .tensor_index = 2, .class_id = "shake",  .name = "shake",  .role = RB_AI_ROLE_ACTIVITY,   .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.55f, .cooldown_ms = 400 },
            },
        };
        memcpy(pkg.digest_sha256, k_imu_model_3c_sha256, RB_AI_SHA256_BYTES);
        rb_ai_config_t cfg = { .struct_size = sizeof(cfg), .modality = RB_AI_MODALITY_IMU, .arena = g_arena, .arena_bytes = sizeof(g_arena), .async_dispatch = true };
        rb_ai_sub_t *sub = NULL;
        if (rb_ai_create(&cfg, &g_ai) != ESP_OK || rb_ai_load_embedded(g_ai, &pkg) != ESP_OK ||
            rb_ai_on_result(g_ai, on_ai_publish, NULL, &sub) != ESP_OK || rb_ai_start(g_ai) != ESP_OK) return;
    } else if (use_mic) {
        rb_mic_init(&g_mic, NULL, 0, NULL, NULL, NULL, NULL);
        (void)bsp_mic_enable(1);
        bsp_mic_gain(75);
        if (rb_speech_init(&(rb_speech_config_t){ .node = NULL, .mic = &g_mic }) != 0) return;
        uint8_t digest[32] = {0}, n_cls = 0; uint32_t gen = 0;
        (void)rb_speech_get_model_identity(digest, &gen, &n_cls);
        if (n_cls == 0 || n_cls > RB_AI_MAX_CLASSES) n_cls = 6;
        rb_ai_model_package_t pkg = {
            .struct_size = sizeof(pkg), .format_version = 1,
            .model_id = "telem-speech", .model_version = "1.0.0",
            .modality = RB_AI_MODALITY_KWS, .feature_profile = "kws_fft_mel_v1",
            .sample_rate_hz = 16000, .hop_ms = 20, .smoothing_window = 1,
            .default_threshold = 0.55f, .allow_no_background_oneshot = true, .class_count = n_cls,
        };
        for (uint8_t i = 0; i < n_cls; i++) {
            uint8_t is_bg = 0, rgb[3] = {0}, rv = 0;
            rb_ai_class_spec_t *cs = &pkg.classes[i]; cs->tensor_index = i;
            if (rb_speech_get_class_info((int)i, cs->name, sizeof(cs->name), &is_bg, rgb, &rv) != 0) snprintf(cs->name, sizeof(cs->name), "cls_%u", i);
            memcpy(cs->class_id, cs->name, sizeof(cs->class_id));
            cs->role = is_bg ? RB_AI_ROLE_BACKGROUND : RB_AI_ROLE_COMMAND;
            cs->policy = is_bg ? RB_AI_POLICY_RESULT_ONLY : RB_AI_POLICY_SPEECH_UTTERANCE;
            cs->threshold = 0.55f; cs->cooldown_ms = 700;
        }
        rb_ai_config_t cfg = { .struct_size = sizeof(cfg), .modality = RB_AI_MODALITY_KWS, .async_dispatch = true };
        rb_ai_sub_t *sub = NULL;
        if (rb_ai_create(&cfg, &g_ai) != ESP_OK || rb_ai_load_embedded(g_ai, &pkg) != ESP_OK ||
            rb_ai_on_result(g_ai, on_ai_publish, NULL, &sub) != ESP_OK || rb_ai_start(g_ai) != ESP_OK) return;
        rb_speech_set_result_cb(on_speech_scores, NULL);
        (void)rb_speech_set_enabled(1);
    }

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    int has_gfx = (disp && fb && rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) == 0);

    if (use_imu) xTaskCreate(imu_acq_task, "imu_acq", 8192, NULL, 6, NULL);
    int16_t pcm[320 * 2];
    uint32_t tick = 0;

    while (1) {
        if (use_mic) {
            size_t got = bsp_audio_read(pcm, 320);
            if (got > 0) { (void)rb_speech_feed_pcm(pcm, got); }
        }
        rb_spin_once(&g_node);
        if (has_gfx && (tick % 25u) == 0u) {
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
            rbgfx_text_scaled(&gfx, 12, 15, "20 AI Telemetry", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
            rbgfx_text_fmt(&gfx, 14, 58, RBGFX_CYAN, RBGFX_BLACK, "Board: %s (%s)",
                           bsp_hw_model(), use_imu ? "IMU" : (use_mic ? "MIC" : "NONE"));
            rbgfx_text_fmt(&gfx, 14, 84, RBGFX_GREEN, RBGFX_BLACK, "Last event: %s", g_last_lbl);
            rbgfx_text_fmt(&gfx, 14, 110, RBGFX_WHITE, RBGFX_BLACK, "Published : %lu (0x70)", (unsigned long)g_pub_cnt);
            rbgfx_text(&gfx, 14, 150, "Decode with tools/host_event_monitor.py", RBGFX_GRAY, RBGFX_BLACK);
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(use_imu ? 20 : 10));
    }
}
