/*
 * 14-motion-ai-callbacks — ROBOTOS Firmware Workshop (Level 4, WS28P)
 *
 * Demonstrates:
 *   1. High-level rb_ai_service_t (zero sensor/ring/arena boilerplate)
 *   2. Stable class-ID callbacks via rb_ai_on_class_id() (shake & rotate)
 *   3. Shake triggers real audio feedback via bsp_audio_write()
 *   4. Rotate cycles LCD display pages (Summary / Timing / Controls)
 *   5. RB_AI_POLICY_ONE_SHOT + explicit rb_ai_rearm() via touch button
 */
#include <math.h>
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

static rb_ai_service_t      *g_svc = NULL;
static rb_ai_model_package_t g_pkg;
static volatile uint8_t  g_page = 0;
static volatile uint32_t g_shake_hits = 0;
static volatile uint32_t g_rotate_hits = 0;
static volatile uint32_t g_lift_hits = 0;
static volatile uint8_t  g_beep_req = 0;
static volatile uint32_t g_last_inf_us = 0;

static void on_shake(const rb_ai_event_t *ev, void *user) {
    (void)user;
    if (ev->kind == RB_AI_EVENT_RECOGNITION || ev->kind == RB_AI_EVENT_ENTER) {
        g_shake_hits++;
        g_page = 0;
        g_beep_req = 1;
        g_last_inf_us = ev->infer_us;
        printf("CB_SHAKE kind=%d score=%.3f count=%lu\n",
               (int)ev->kind, (double)ev->score, (unsigned long)g_shake_hits);
    }
}

static void on_rotate(const rb_ai_event_t *ev, void *user) {
    (void)user;
    if (ev->kind == RB_AI_EVENT_ENTER || ev->kind == RB_AI_EVENT_RECOGNITION) {
        g_rotate_hits++;
        g_page = 1;
        g_last_inf_us = ev->infer_us;
        printf("CB_CIRCLE kind=%d page=%u count=%lu\n",
               (int)ev->kind, (unsigned)g_page, (unsigned long)g_rotate_hits);
    }
}

static void on_lift(const rb_ai_event_t *ev, void *user) {
    (void)user;
    if (ev->kind == RB_AI_EVENT_ENTER || ev->kind == RB_AI_EVENT_RECOGNITION) {
        g_lift_hits++;
        g_page = 2;
        g_beep_req = 1;
        g_last_inf_us = ev->infer_us;
        printf("CB_LIFT kind=%d count=%lu\n", (int)ev->kind, (unsigned long)g_lift_hits);
    }
}

static void on_rearm_action(void) {
    if (g_svc) {
        (void)rb_ai_rearm(rb_ai_service_get_ai(g_svc));
        printf("ONE_SHOT rearmed via touch button.\n");
    }
}

static void audio_feedback_task(void *arg) {
    (void)arg;
    if (bsp_audio_init() != 0) {
        vTaskDelete(NULL);
        return;
    }
    bsp_audio_volume(32);
    int16_t pcm[256 * 2];
    const float step = 6.2831853f * 784.0f / 16000.0f;
    while (1) {
        if (g_beep_req) {
            g_beep_req = 0;
            float ph = 0.0f;
            for (int b = 0; b < 4; b++) {
                for (int i = 0; i < 256; i++) {
                    int16_t s = (int16_t)(sinf(ph) * 5200.0f);
                    pcm[i * 2] = s; pcm[i * 2 + 1] = s;
                    ph += step;
                }
                (void)bsp_audio_write(pcm, 256);
            }
            memset(pcm, 0, sizeof(pcm));
            for (int b = 0; b < 6; b++) {
                (void)bsp_audio_write(pcm, 256);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(20));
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
            rbgfx_text_fmt(&gfx, 12, 40, RBGFX_RED, RBGFX_BLACK, "No IMU on %s (use ws28p)", bsp_hw_model());
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        return;
    }

    g_pkg = (rb_ai_model_package_t){
        .struct_size = sizeof(g_pkg), .format_version = 1,
        .model_id = "imu-gesture-4c", .model_version = "1.0.0",
        .verify_digest = true, .modality = RB_AI_MODALITY_IMU,
        .feature_profile = RB_IMU_FEATURES_ID,
        .model_bytes = k_trained_imu_4c_tflite, .model_size = sizeof(k_trained_imu_4c_tflite),
        .arena_required_bytes = 64u * 1024u,
        .sample_rate_hz = 50, .window_samples = 100, .hop_ms = 200,
        .smoothing_window = 1, .default_threshold = 0.55f, .class_count = 4,
        .classes = {
            { .tensor_index = 0, .class_id = "idle",   .name = "idle",   .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY },
            { .tensor_index = 1, .class_id = "shake",  .name = "shake",  .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 600 },
            { .tensor_index = 2, .class_id = "circle", .name = "circle", .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 },
            { .tensor_index = 3, .class_id = "lift",   .name = "lift",   .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 },
        },
    };
    memcpy(g_pkg.digest_sha256, k_trained_imu_4c_sha256, RB_AI_SHA256_BYTES);

    rb_ai_service_config_t cfg = {
        .struct_size = sizeof(cfg),
        .modality = RB_AI_MODALITY_IMU,
        .arena_bytes = 64u * 1024u,
        .auto_fallback_embedded = true,
        .fallback_pkg = &g_pkg,
    };
    rb_ai_sub_t *sub_s = NULL, *sub_r = NULL, *sub_l = NULL;
    if (rb_ai_service_create(&cfg, &g_svc) != ESP_OK ||
        rb_ai_service_load_partition(g_svc, "tflm_models") != ESP_OK) {
        printf("Motion callback init failed.\n");
        return;
    }
    rb_ai_t *ai = rb_ai_service_get_ai(g_svc);
    (void)rb_ai_on_class_id(ai, "shake", on_shake, NULL, &sub_s);
    (void)rb_ai_on_class_id(ai, "circle", on_rotate, NULL, &sub_r);
    (void)rb_ai_on_class_id(ai, "lift", on_lift, NULL, &sub_l);
    if (rb_ai_service_start(g_svc) != ESP_OK) {
        printf("Motion callback start failed.\n");
        return;
    }

    xTaskCreate(audio_feedback_task, "cb_audio", 4096, NULL, 5, NULL);

    uint32_t tick = 0;
    int touch_prev = 0;
    while (1) {
        bsp_touch_sample_t smp = {0};
        int touch_now = (bsp_touch_read(&smp) == 0 && smp.n > 0 && smp.pts[0].event != 1);
        if (touch_now && !touch_prev && smp.pts[0].y >= 180) {
            on_rearm_action();
        }
        touch_prev = touch_now;

        if (has_gfx && (tick % 8u) == 0u) {
            uint32_t total = g_shake_hits + g_rotate_hits + g_lift_hits;
            uint16_t hero_bg = RBGFX_RGB(44, 50, 62);
            const char *hero_txt = "READY";
            if (total > 0u) {
                if (g_page == 0)      { hero_bg = RBGFX_RGB(190, 44, 44);  hero_txt = "SHAKE!";  }
                else if (g_page == 1) { hero_bg = RBGFX_RGB(38, 112, 210); hero_txt = "CIRCLE!"; }
                else                  { hero_bg = RBGFX_RGB(34, 148, 70);  hero_txt = "LIFT!";   }
            }
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
            rbgfx_text_scaled(&gfx, 16, 15, "14 Motion CB", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);

            rbgfx_fill_round_rect(&gfx, 8, 48, disp->res.width - 16, 58, 8, hero_bg);
            rbgfx_text_scaled(&gfx, 22, 56, hero_txt, RBGFX_WHITE, hero_bg, 2);
            rbgfx_text_fmt(&gfx, 22, 86, RBGFX_WHITE, hero_bg,
                           total ? "Last infer: %lu us (ONE_SHOT)" : "Move: Shake / Circle / Lift",
                           (unsigned long)g_last_inf_us);

            const char *titles[3] = { "SHAKE", "CIRCLE", "LIFT" };
            const char *acts[3]   = { "Audio", "Page", "Chime" };
            uint32_t    cnts[3]   = { g_shake_hits, g_rotate_hits, g_lift_hits };
            uint16_t    cols[3]   = { RBGFX_RGB(210, 56, 56), RBGFX_RGB(48, 132, 232), RBGFX_RGB(44, 172, 84) };
            for (int i = 0; i < 3; i++) {
                uint16_t cx = (uint16_t)(8 + i * 104);
                rbgfx_fill_round_rect(&gfx, cx, 114, 96, 62, 6, RBGFX_RGB(26, 30, 38));
                rbgfx_fill_rect(&gfx, cx + 4, 114, 88, 4, cols[i]);
                rbgfx_text(&gfx, cx + 10, 124, titles[i], cols[i], RBGFX_RGB(26, 30, 38));
                rbgfx_text_fmt(&gfx, cx + 10, 140, RBGFX_WHITE, RBGFX_RGB(26, 30, 38), "%lu", (unsigned long)cnts[i]);
                rbgfx_text(&gfx, cx + 10, 158, acts[i], RBGFX_GRAY, RBGFX_RGB(26, 30, 38));
            }

            uint16_t btn_bg = RBGFX_RGB(28, 138, 68);
            rbgfx_fill_round_rect(&gfx, 16, 186, disp->res.width - 32, 42, 8, btn_bg);
            rbgfx_text_scaled(&gfx, 48, 198, "REARM ONE-SHOT", RBGFX_WHITE, btn_bg, 2);

            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
