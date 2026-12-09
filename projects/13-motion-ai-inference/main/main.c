/*
 * 13-motion-ai-inference — ROBOTOS Firmware Workshop (Level 4, WS28P)
 *
 * Demonstrates:
 *   1. Acquiring live 50 Hz 6-axis IMU into rb_imu_ring_t
 *   2. Running on-device TFLite Micro + ESP-NN inference via rb_ai_feed_imu()
 *   3. Displaying winning class, confidence, full class score vector, and latency
 *
 * Note: Uses the SDK's deterministic 3-class structural demo FlatBuffer
 * (k_imu_model_3c_tflite) to demonstrate the full on-device pipeline.
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "robotos_ai.h"
#include "robotos_sdk.h"
#include "imu_demo_models.h"
#include "ui/display.h"
#include "ui/gfx.h"

__attribute__((aligned(16))) static uint8_t g_arena[24 * 1024];

static rb_ai_event_t g_last_ev;
static volatile int  g_has_ev = 0;

static void on_motion_result(const rb_ai_event_t *ev, void *user) {
    (void)user;
    g_last_ev = *ev;
    g_has_ev = 1;
    printf("MOTION_INF class=%s score=%.3f pre=%luus inf=%luus\n",
           ev->class_name, (double)ev->score,
           (unsigned long)ev->preprocess_us, (unsigned long)ev->infer_us);
}

static rb_ai_t *g_ai = NULL;

static void imu_acq_task(void *arg) {
    (void)arg;
    static rb_imu_sample_t ring_buf[128], win[100];
    rb_imu_ring_t ring;
    (void)rb_imu_ring_init(&ring, ring_buf, 128, 100000000ULL);
    uint32_t tick = 0;
    TickType_t last_wake = xTaskGetTickCount();
    while (1) {
        float acc[3] = {0}, gyro[3] = {0};
        if (bsp_imu_read(acc, gyro) == 0) {
            rb_imu_sample_t s = { bsp_mono_ns(), { acc[0], acc[1], acc[2], gyro[0], gyro[1], gyro[2] } };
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

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    int has_gfx = (disp && fb && rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) == 0);

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        if (has_gfx) {
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_text(&gfx, 12, 40, "No IMU on this board (use ws28p)", RBGFX_RED, RBGFX_BLACK);
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        return;
    }

    rb_ai_model_package_t pkg = {
        .struct_size = sizeof(pkg), .format_version = 1,
        .model_id = "imu-demo-3c", .model_version = "1.0.0",
        .verify_digest = true, .modality = RB_AI_MODALITY_IMU,
        .feature_profile = RB_IMU_FEATURES_ID,
        .model_bytes = k_imu_model_3c_tflite, .model_size = sizeof(k_imu_model_3c_tflite),
        .arena_required_bytes = sizeof(g_arena),
        .sample_rate_hz = 50, .window_samples = 100, .hop_ms = 200,
        .smoothing_window = 1, .default_threshold = 0.55f, .class_count = 3,
        .classes = {
            { .tensor_index = 0, .class_id = "idle",   .name = "idle",   .display_label = "Idle",
              .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY, .threshold = 0.50f },
            { .tensor_index = 1, .class_id = "rotate", .name = "rotate", .display_label = "Rotate",
              .role = RB_AI_ROLE_ACTIVITY,   .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.55f, .cooldown_ms = 300 },
            { .tensor_index = 2, .class_id = "shake",  .name = "shake",  .display_label = "Shake",
              .role = RB_AI_ROLE_ACTIVITY,   .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.55f, .cooldown_ms = 300 },
        },
    };
    memcpy(pkg.digest_sha256, k_imu_model_3c_sha256, RB_AI_SHA256_BYTES);

    rb_ai_config_t cfg = {
        .struct_size = sizeof(cfg), .modality = RB_AI_MODALITY_IMU,
        .arena = g_arena, .arena_bytes = sizeof(g_arena),
        .event_queue_depth = 16, .async_dispatch = true, .diagnostics_enabled = true,
    };
    rb_ai_sub_t *sub = NULL;
    if (rb_ai_create(&cfg, &g_ai) != ESP_OK || rb_ai_load_embedded(g_ai, &pkg) != ESP_OK ||
        rb_ai_on_result(g_ai, on_motion_result, NULL, &sub) != ESP_OK || rb_ai_start(g_ai) != ESP_OK) {
        printf("Motion AI init failed.\n");
        return;
    }

    printf("13-motion-ai-inference started (board=%s)\n", bsp_hw_model());
    xTaskCreate(imu_acq_task, "imu_acq", 8192, NULL, 6, NULL);

    while (1) {
        if (has_gfx) {
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
            rbgfx_text_scaled(&gfx, 14, 15, "13 Motion AI", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
            if (g_has_ev) {
                rb_ai_event_t ev = g_last_ev;
                rbgfx_text_fmt(&gfx, 12, 52, RBGFX_CYAN, RBGFX_BLACK,
                               "Class: %-10s (%.1f%%)", ev.class_name, (double)(ev.score * 100.0f));
                rbgfx_text_fmt(&gfx, 12, 72, RBGFX_GRAY, RBGFX_BLACK,
                               "Pre: %lu us  Inf: %lu us",
                               (unsigned long)ev.preprocess_us, (unsigned long)ev.infer_us);
                for (uint8_t i = 0; i < ev.class_count && i < 3; i++) {
                    int y = 102 + i * 36;
                    uint16_t bar_w = (uint16_t)(ev.scores[i] * 180.0f);
                    rbgfx_text_fmt(&gfx, 12, y, RBGFX_WHITE, RBGFX_BLACK, "%-7s %3.0f%%",
                                   pkg.classes[i].display_label, (double)(ev.scores[i] * 100.0f));
                    rbgfx_fill_rect(&gfx, 118, y + 2, 180, 14, RBGFX_RGB(40, 44, 52));
                    if (bar_w > 0) {
                        rbgfx_fill_rect(&gfx, 118, y + 2, bar_w, 14,
                                        (i == ev.tensor_index) ? RBGFX_GREEN : RBGFX_CYAN);
                    }
                }
            } else {
                rbgfx_text(&gfx, 12, 60, "Collecting 100-sample IMU window...", RBGFX_YELLOW, RBGFX_BLACK);
            }
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}
