/*
 * 18-ai-smart-controller — ROBOTOS Firmware Workshop (Level 4, Both)
 *
 * Demonstrates:
 *   1. Board-capability-aware modality selection:
 *        - WS28P  -> IMU Motion AI
 *        - ES3C28P -> Microphone Speech AI
 *   2. Explicit Arm / Disarm state machine controlled via touch UI
 *   3. Harmless demo actuator output (LCD state + LED + safe audio confirmation)
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "robotos_ai.h"
#include "robotos_sdk.h"
#include "robotos_speech.h"
#include "imu_demo_models.h"
#include "rb_button.h"
#include "rb_label.h"
#include "rb_screen.h"

__attribute__((aligned(16))) static uint8_t g_arena[24 * 1024];

static rb_ai_t         *g_ai = NULL;
static rb_mic_t         g_mic;
static volatile int     g_armed = 1;
static volatile uint32_t g_triggers = 0;
static char             g_last_act[48] = "idle";
static rb_label_t       g_state_lbl, g_act_lbl;
static rb_button_t      g_arm_btn;

static void on_speech_scores(void *user, const float *scores, uint8_t class_count,
                             uint16_t class_id, const char *label,
                             uint32_t invoke_ms, uint8_t alert) {
    (void)user; (void)class_id; (void)label; (void)alert;
    if (g_ai && g_armed && scores && class_count > 0) {
        (void)rb_ai_feed_scores(g_ai, bsp_mono_ns(), RB_AI_CLOCK_MONOTONIC_NS,
                                scores, class_count, 0u, invoke_ms * 1000u, true);
    }
}

static void on_ctrl_event(const rb_ai_event_t *ev, void *user) {
    (void)user;
    if (!g_armed) return;
    if (ev->role == RB_AI_ROLE_BACKGROUND) return;
    if (ev->kind == RB_AI_EVENT_ENTER || ev->kind == RB_AI_EVENT_RECOGNITION) {
        g_triggers++;
        snprintf(g_last_act, sizeof(g_last_act), "%.16s (%d%%)",
                 ev->class_name, (int)(ev->score * 100.0f));
        if (bsp_caps() & BOARD_CAP_LED) bsp_led_rgb(0, 96, 48);
        printf("SMART_CTRL trigger=%s score=%.3f total=%lu\n",
               ev->class_name, (double)ev->score, (unsigned long)g_triggers);
    }
}

static void on_arm_click(rb_button_t *btn, rb_button_event_t ev, void *user) {
    (void)btn; (void)user;
    if (ev != RB_BUTTON_EV_CLICK) return;
    g_armed = !g_armed;
    if (g_ai) {
        if (g_armed) (void)rb_ai_start(g_ai);
        else (void)rb_ai_stop(g_ai);
    }
    if (!g_armed && (bsp_caps() & BOARD_CAP_LED)) bsp_led_rgb(24, 0, 0);
    rb_button_set_label(&g_arm_btn, g_armed ? "DISARM CONTROLLER" : "ARM CONTROLLER");
    rb_button_set_style(&g_arm_btn, g_armed ? RB_STYLE_DANGER : RB_STYLE_SUCCESS);
    rb_button_redraw(&g_arm_btn);
}

static void imu_acq_task(void *arg) {
    (void)arg;
    static rb_imu_sample_t ring_buf[128], win[100];
    rb_imu_ring_t ring;
    (void)rb_imu_ring_init(&ring, ring_buf, 128, 100000000ULL);
    uint32_t tick = 0;
    TickType_t last_wake = xTaskGetTickCount();
    while (1) {
        if (g_armed) {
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

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) return;

    rb_screen_t scr;
    rb_layout_t root;
    rb_label_t  title;

    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 4, 1, 8);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "18 Smart Controller");
    rb_layout_add(&root, &title.base);

    rb_label_init(&g_state_lbl);
    rb_layout_add(&root, &g_state_lbl.base);

    rb_label_init(&g_act_lbl);
    rb_layout_add(&root, &g_act_lbl.base);

    rb_button_init(&g_arm_btn);
    rb_button_set_label(&g_arm_btn, "DISARM CONTROLLER");
    rb_button_set_style(&g_arm_btn, RB_STYLE_DANGER);
    rb_button_set_on_event(&g_arm_btn, on_arm_click, NULL);
    rb_layout_add(&root, &g_arm_btn.base);
    rb_screen_reflow(&scr);

    if (use_imu) {
        rb_ai_model_package_t pkg = {
            .struct_size = sizeof(pkg), .format_version = 1,
            .model_id = "ctrl-imu-3c", .model_version = "1.0.0",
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
            rb_ai_on_result(g_ai, on_ctrl_event, NULL, &sub) != ESP_OK || rb_ai_start(g_ai) != ESP_OK) return;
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
            .model_id = "ctrl-speech", .model_version = "1.0.0",
            .modality = RB_AI_MODALITY_KWS, .feature_profile = "kws_fft_mel_v1",
            .sample_rate_hz = 16000, .hop_ms = 20, .smoothing_window = 1,
            .default_threshold = 0.58f, .allow_no_background_oneshot = true, .class_count = n_cls,
        };
        for (uint8_t i = 0; i < n_cls; i++) {
            uint8_t is_bg = 0, rgb[3] = {0}, rv = 0;
            rb_ai_class_spec_t *cs = &pkg.classes[i]; cs->tensor_index = i;
            if (rb_speech_get_class_info((int)i, cs->name, sizeof(cs->name), &is_bg, rgb, &rv) != 0) snprintf(cs->name, sizeof(cs->name), "cls_%u", i);
            memcpy(cs->class_id, cs->name, sizeof(cs->class_id));
            cs->role = is_bg ? RB_AI_ROLE_BACKGROUND : RB_AI_ROLE_COMMAND;
            cs->policy = is_bg ? RB_AI_POLICY_RESULT_ONLY : RB_AI_POLICY_SPEECH_UTTERANCE;
            cs->threshold = 0.58f; cs->cooldown_ms = 700;
        }
        rb_ai_config_t cfg = { .struct_size = sizeof(cfg), .modality = RB_AI_MODALITY_KWS, .async_dispatch = true };
        rb_ai_sub_t *sub = NULL;
        if (rb_ai_create(&cfg, &g_ai) != ESP_OK || rb_ai_load_embedded(g_ai, &pkg) != ESP_OK ||
            rb_ai_on_result(g_ai, on_ctrl_event, NULL, &sub) != ESP_OK || rb_ai_start(g_ai) != ESP_OK) return;
        rb_speech_set_result_cb(on_speech_scores, NULL);
        (void)rb_speech_set_enabled(1);
    }

    if (use_imu) xTaskCreate(imu_acq_task, "imu_acq", 8192, NULL, 6, NULL);
    int16_t pcm[320 * 2];
    uint32_t tick = 0;

    while (1) {
        if (use_mic && g_armed) {
            size_t got = bsp_audio_read(pcm, 320);
            if (got > 0) { (void)rb_speech_feed_pcm(pcm, got); }
        }
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) (void)rb_button_feed_touch(&g_arm_btn, &smp);
        if ((tick % 10u) == 0u) {
            rb_label_printf(&g_state_lbl, "Board:%s Mode:%s State:%s",
                            bsp_hw_model(), use_imu ? "IMU" : (use_mic ? "MIC" : "NONE"),
                            g_armed ? "ARMED" : "DISARMED");
            rb_label_printf(&g_act_lbl, "Last:%s  Triggers:%lu", g_last_act, (unsigned long)g_triggers);
            rb_display_flush(&disp);
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(use_imu ? 20 : 10));
    }
}
