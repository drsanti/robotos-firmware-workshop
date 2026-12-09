/*
 * 14-motion-ai-callbacks — ROBOTOS Firmware Workshop (Level 4, WS28P)
 *
 * Demonstrates:
 *   1. Stable class-ID callbacks via rb_ai_on_class_id() (shake & rotate)
 *   2. Shake triggers real audio feedback via bsp_audio_write()
 *   3. Rotate cycles LCD display pages (Summary / Timing / Controls)
 *   4. RB_AI_POLICY_ONE_SHOT + explicit rb_ai_rearm() via touch button
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "robotos_ai.h"
#include "robotos_sdk.h"
#include "imu_demo_models.h"
#include "rb_button.h"
#include "rb_label.h"
#include "rb_screen.h"

__attribute__((aligned(16))) static uint8_t g_arena[24 * 1024];

static rb_ai_t         *g_ai = NULL;
static volatile uint8_t g_page = 0;
static volatile uint32_t g_shake_hits = 0;
static volatile uint32_t g_rotate_hits = 0;
static volatile uint8_t g_beep_req = 0;
static volatile uint32_t g_last_inf_us = 0;

static void on_shake(const rb_ai_event_t *ev, void *user) {
    (void)user;
    if (ev->kind == RB_AI_EVENT_RECOGNITION || ev->kind == RB_AI_EVENT_ENTER) {
        g_shake_hits++;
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
        g_page = (uint8_t)((g_page + 1u) % 3u);
        g_last_inf_us = ev->infer_us;
        printf("CB_ROTATE kind=%d page=%u count=%lu\n",
               (int)ev->kind, (unsigned)g_page, (unsigned long)g_rotate_hits);
    }
}

static void on_rearm_btn(rb_button_t *btn, rb_button_event_t ev, void *user) {
    (void)btn; (void)user;
    if (ev == RB_BUTTON_EV_CLICK && g_ai) {
        (void)rb_ai_rearm(g_ai);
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
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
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

    rb_display_t disp;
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
    rb_layout_add(&root, &info.base);

    rb_label_init(&detail);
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

    rb_ai_model_package_t pkg = {
        .struct_size = sizeof(pkg), .format_version = 1,
        .model_id = "imu-cb-3c", .model_version = "1.0.0",
        .verify_digest = true, .modality = RB_AI_MODALITY_IMU,
        .feature_profile = RB_IMU_FEATURES_ID,
        .model_bytes = k_imu_model_3c_tflite, .model_size = sizeof(k_imu_model_3c_tflite),
        .arena_required_bytes = sizeof(g_arena),
        .sample_rate_hz = 50, .window_samples = 100, .hop_ms = 200,
        .smoothing_window = 1, .default_threshold = 0.55f, .class_count = 3,
        .classes = {
            { .tensor_index = 0, .class_id = "idle",   .name = "idle",   .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY },
            { .tensor_index = 1, .class_id = "rotate", .name = "rotate", .role = RB_AI_ROLE_ACTIVITY,   .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.55f, .cooldown_ms = 500 },
            { .tensor_index = 2, .class_id = "shake",  .name = "shake",  .role = RB_AI_ROLE_ACTIVITY,   .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 600 },
        },
    };
    memcpy(pkg.digest_sha256, k_imu_model_3c_sha256, RB_AI_SHA256_BYTES);

    rb_ai_config_t cfg = {
        .struct_size = sizeof(cfg), .modality = RB_AI_MODALITY_IMU,
        .arena = g_arena, .arena_bytes = sizeof(g_arena), .async_dispatch = true,
    };
    rb_ai_sub_t *sub_s = NULL, *sub_r = NULL;
    if (rb_ai_create(&cfg, &g_ai) != ESP_OK || rb_ai_load_embedded(g_ai, &pkg) != ESP_OK ||
        rb_ai_on_class_id(g_ai, "shake", on_shake, NULL, &sub_s) != ESP_OK ||
        rb_ai_on_class_id(g_ai, "rotate", on_rotate, NULL, &sub_r) != ESP_OK ||
        rb_ai_start(g_ai) != ESP_OK) {
        printf("Motion callback init failed.\n");
        return;
    }

    xTaskCreate(audio_feedback_task, "cb_audio", 4096, NULL, 5, NULL);
    xTaskCreate(imu_acq_task, "imu_acq", 8192, NULL, 6, NULL);

    uint32_t tick = 0;
    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            (void)rb_button_feed_touch(&rearm_btn, &smp);
        }
        if ((tick % 10u) == 0u) {
            rb_label_printf(&info, "Page %u/3  Shake:%lu  Rot:%lu",
                            (unsigned)(g_page + 1u), (unsigned long)g_shake_hits, (unsigned long)g_rotate_hits);
            if (g_page == 0) {
                rb_label_set_text(&detail, "Shake=Audio Chime (ONE_SHOT)");
            } else if (g_page == 1) {
                rb_label_set_text(&detail, "Rotate=Next Page (TRANSITION)");
            } else {
                rb_label_printf(&detail, "Last infer: %lu us", (unsigned long)g_last_inf_us);
            }
            rb_display_flush(&disp);
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
