/*
 * 13-motion-ai-inference — ROBOTOS Firmware Workshop (Level 4, WS28P)
 *
 * Demonstrates:
 *   1. High-level rb_ai_service_t (manages 50 Hz IMU acquisition, ring buffer,
 *      windowing, and TFLite Micro + ESP-NN inference inside the closed-source SDK)
 *   2. Loading a Studio-deployed model from "tflm_models" flash partition with
 *      automatic fallback to the embedded 4-class trained model (Idle/Shake/Circle/Lift)
 *   3. Displaying winning class, confidence, dynamic class score bars, and latency
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "robotos_ai.h"
#include "robotos_ai_service.h"
#include "robotos_sdk.h"
#include "trained_imu_model.h"
#include "ui/display.h"
#include "ui/gfx.h"

static rb_ai_service_t *g_svc = NULL;
static rb_ai_event_t    g_last_ev;
static volatile int     g_has_ev = 0;
static rb_ai_model_package_t g_fallback_pkg;
static rb_ai_model_package_t g_active_pkg;

static void on_motion_result(const rb_ai_event_t *ev, void *user) {
    (void)user;
    g_last_ev = *ev;
    g_has_ev = 1;
    printf("MOTION_INF class=%s score=%.3f pre=%luus inf=%luus\n",
           ev->class_name, (double)ev->score,
           (unsigned long)ev->preprocess_us, (unsigned long)ev->infer_us);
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

    g_fallback_pkg = (rb_ai_model_package_t){
        .struct_size = sizeof(g_fallback_pkg), .format_version = 1,
        .model_id = "imu-gesture-4c", .model_version = "1.0.0",
        .verify_digest = true, .modality = RB_AI_MODALITY_IMU,
        .feature_profile = RB_IMU_FEATURES_ID,
        .model_bytes = k_trained_imu_4c_tflite, .model_size = sizeof(k_trained_imu_4c_tflite),
        .arena_required_bytes = 64u * 1024u,
        .sample_rate_hz = 50, .window_samples = 100, .hop_ms = 200,
        .smoothing_window = 1, .default_threshold = 0.55f, .class_count = 4,
        .classes = {
            { .tensor_index = 0, .class_id = "idle",   .name = "idle",   .display_label = "Idle",
              .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY, .threshold = 0.50f },
            { .tensor_index = 1, .class_id = "shake",  .name = "shake",  .display_label = "Shake",
              .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 },
            { .tensor_index = 2, .class_id = "circle", .name = "circle", .display_label = "Circle",
              .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 },
            { .tensor_index = 3, .class_id = "lift",   .name = "lift",   .display_label = "Lift",
              .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 },
        },
    };
    memcpy(g_fallback_pkg.digest_sha256, k_trained_imu_4c_sha256, RB_AI_SHA256_BYTES);

    rb_ai_service_config_t cfg = {
        .struct_size = sizeof(cfg),
        .modality = RB_AI_MODALITY_IMU,
        .arena_bytes = 64u * 1024u,
        .auto_fallback_embedded = true,
        .fallback_pkg = &g_fallback_pkg,
    };
    rb_ai_sub_t *sub = NULL;
    esp_err_t err = rb_ai_service_create(&cfg, &g_svc);
    if (err == ESP_OK) err = rb_ai_service_load_partition(g_svc, "tflm_models");
    if (err == ESP_OK) err = rb_ai_on_result(rb_ai_service_get_ai(g_svc), on_motion_result, NULL, &sub);
    if (err == ESP_OK) err = rb_ai_service_start(g_svc);
    if (err != ESP_OK) {
        printf("Motion AI init failed: %s (0x%x)\n", esp_err_to_name(err), (unsigned)err);
        return;
    }

    (void)rb_ai_get_active_package(rb_ai_service_get_ai(g_svc), &g_active_pkg);
    printf("13-motion-ai-inference started (board=%s model=%s classes=%u)\n",
           bsp_hw_model(), g_active_pkg.model_id, (unsigned)g_active_pkg.class_count);

    if (has_gfx) {
        rbgfx_fill(&gfx, RBGFX_BLACK);
        rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
        rbgfx_text_scaled(&gfx, 14, 15, "13 Motion AI", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
        bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
    }

    while (1) {
        if (has_gfx) {
            rbgfx_fill_rect(&gfx, 0, 48, disp->res.width, disp->res.height - 48, RBGFX_BLACK);
            if (g_has_ev) {
                rb_ai_event_t ev = g_last_ev;
                rbgfx_text_fmt(&gfx, 12, 52, RBGFX_CYAN, RBGFX_BLACK,
                               "Class: %-10s (%.1f%%)", ev.class_name, (double)(ev.score * 100.0f));
                rbgfx_text_fmt(&gfx, 12, 72, RBGFX_GRAY, RBGFX_BLACK,
                               "Pre: %lu us  Inf: %lu us",
                               (unsigned long)ev.preprocess_us, (unsigned long)ev.infer_us);
                for (uint8_t i = 0; i < ev.class_count && i < 4; i++) {
                    int y = 100 + i * 32;
                    uint16_t bar_w = (uint16_t)(ev.scores[i] * 180.0f);
                    const char *lbl = g_active_pkg.classes[i].display_label[0]
                                          ? g_active_pkg.classes[i].display_label
                                          : g_active_pkg.classes[i].name;
                    rbgfx_text_fmt(&gfx, 12, y, RBGFX_WHITE, RBGFX_BLACK, "%-8.8s %3.0f%%",
                                   lbl, (double)(ev.scores[i] * 100.0f));
                    rbgfx_fill_rect(&gfx, 122, y + 2, 180, 14, RBGFX_RGB(40, 44, 52));
                    if (bar_w > 0) {
                        rbgfx_fill_rect(&gfx, 122, y + 2, bar_w, 14,
                                        (i == ev.tensor_index) ? RBGFX_GREEN : RBGFX_CYAN);
                    }
                }
            } else {
                rbgfx_text(&gfx, 12, 52, "Collecting 100-sample IMU window...", RBGFX_YELLOW, RBGFX_BLACK);
                for (uint8_t i = 0; i < g_active_pkg.class_count && i < 4; i++) {
                    int y = 100 + i * 32;
                    const char *lbl = g_active_pkg.classes[i].display_label[0]
                                          ? g_active_pkg.classes[i].display_label
                                          : g_active_pkg.classes[i].name;
                    rbgfx_text_fmt(&gfx, 12, y, RBGFX_GRAY, RBGFX_BLACK, "%-8.8s   0%%", lbl);
                    rbgfx_fill_rect(&gfx, 122, y + 2, 180, 14, RBGFX_RGB(60, 64, 72));
                }
            }
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}
