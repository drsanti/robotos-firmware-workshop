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
#include "rb_button.h"
#include "rb_label.h"
#include "rb_screen.h"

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

static void on_rearm_btn(rb_button_t *btn, rb_button_event_t ev, void *user) {
    (void)btn; (void)user;
    if (ev == RB_BUTTON_EV_CLICK && g_svc) {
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

    rb_display_t disp = {0};
    if (rb_display_open(&disp) != 0) return;

    rb_screen_t scr;
    rb_layout_t root;
    rb_label_t  title, info, detail;
    rb_button_t rearm_btn;

    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 4, 1, 8);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "14 Motion Callbacks");
    rb_layout_add(&root, &title.base);

    rb_label_init(&info);
    rb_label_set_align(&info, RB_LABEL_ALIGN_CENTER);
    rb_layout_add(&root, &info.base);

    rb_label_init(&detail);
    rb_label_set_scale(&detail, 2);
    rb_label_set_align(&detail, RB_LABEL_ALIGN_CENTER);
    rb_label_set_style(&detail, RB_STYLE_SECONDARY);
    rb_layout_add(&root, &detail.base);

    rb_button_init(&rearm_btn);
    rb_button_set_label(&rearm_btn, "Rearm One-Shot");
    rb_button_set_style(&rearm_btn, RB_STYLE_SUCCESS);
    rb_button_set_on_event(&rearm_btn, on_rearm_btn, NULL);
    rb_layout_add(&root, &rearm_btn.base);

    rb_screen_reflow(&scr);

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        rb_label_printf(&info, "No IMU on %s (flash to ws28p)", bsp_hw_model());
        rb_display_flush(&disp);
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
    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            (void)rb_button_feed_touch(&rearm_btn, &smp);
        }
        if ((tick % 10u) == 0u) {
            rb_label_printf(&info, "Shake:%lu  Circle:%lu  Lift:%lu",
                            (unsigned long)g_shake_hits, (unsigned long)g_rotate_hits, (unsigned long)g_lift_hits);
            if (g_page == 0) {
                rb_label_set_style(&detail, g_shake_hits ? RB_STYLE_DANGER : RB_STYLE_SECONDARY);
                rb_label_set_text(&detail, g_shake_hits ? "SHAKE! (Audio)" : "Ready: Shake/Circle/Lift");
            } else if (g_page == 1) {
                rb_label_set_style(&detail, RB_STYLE_INFO);
                rb_label_set_text(&detail, "CIRCLE! (Page)");
            } else {
                rb_label_set_style(&detail, RB_STYLE_SUCCESS);
                rb_label_printf(&detail, "LIFT! (%lu us)", (unsigned long)g_last_inf_us);
            }
            rb_display_flush(&disp);
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
