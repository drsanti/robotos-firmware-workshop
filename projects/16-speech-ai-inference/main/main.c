/*
 * 16-speech-ai-inference — ROBOTOS Firmware Workshop (Level 4, ES3C28P)
 *
 * Demonstrates:
 *   1. Standalone 16 kHz microphone capture + DS-CNN KWS via rb_speech_init(NULL)
 *   2. Dynamic class metadata discovery via rb_speech_get_class_info()
 *   3. Forwarding full probs_q8 score vectors to rb_ai_feed_scores()
 *   4. Displaying recognized keyword, confidence, and full score bars on LCD
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "robotos_ai.h"
#include "robotos_speech.h"
#include "ui/display.h"
#include "ui/gfx.h"

static rb_ai_t      *g_ai = NULL;
static rb_mic_t      g_mic;
static rb_ai_event_t g_last_ev;
static volatile int  g_has_ev = 0;

static void on_speech_scores(void *user, const float *scores, uint8_t class_count,
                             uint16_t class_id, const char *label,
                             uint32_t invoke_ms, uint8_t alert) {
    (void)user; (void)class_id; (void)label; (void)alert;
    if (g_ai && scores && class_count > 0) {
        (void)rb_ai_feed_scores(g_ai, bsp_mono_ns(), RB_AI_CLOCK_MONOTONIC_NS,
                                scores, class_count, 0u, invoke_ms * 1000u, true);
    }
}

static void on_speech_ev(const rb_ai_event_t *ev, void *user) {
    (void)user;
    g_last_ev = *ev;
    g_has_ev = 1;
    printf("SPEECH_INF kw=%s score=%.3f inf=%luus\n",
           ev->class_name, (double)ev->score, (unsigned long)ev->infer_us);
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    int has_gfx = (disp && fb && rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) == 0);

    if (!(bsp_caps() & BOARD_CAP_MIC)) {
        if (has_gfx) {
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_text(&gfx, 12, 40, "No MIC on this board (use es3c28p)", RBGFX_RED, RBGFX_BLACK);
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        return;
    }

    rb_mic_init(&g_mic, NULL, 0, NULL, NULL, NULL, NULL);
    (void)bsp_mic_enable(1);
    bsp_mic_gain(75);
    if (rb_speech_init(&(rb_speech_config_t){ .node = NULL, .mic = &g_mic }) != 0) {
        printf("rb_speech_init failed.\n");
        return;
    }

    uint8_t digest[32] = {0}, n_cls = 0;
    uint32_t gen = 0;
    (void)rb_speech_get_model_identity(digest, &gen, &n_cls);
    if (n_cls == 0 || n_cls > RB_AI_MAX_CLASSES) n_cls = 6;

    rb_ai_model_package_t pkg = {
        .struct_size = sizeof(pkg), .format_version = 1,
        .model_id = "speech-kws-active", .model_version = "1.0.0",
        .modality = RB_AI_MODALITY_KWS, .feature_profile = "kws_fft_mel_v1",
        .sample_rate_hz = 16000, .hop_ms = 20, .smoothing_window = 1,
        .default_threshold = 0.55f, .allow_no_background_oneshot = true,
        .class_count = n_cls,
    };
    for (uint8_t i = 0; i < n_cls; i++) {
        uint8_t is_bg = 0, rgb[3] = {0}, rgb_v = 0;
        rb_ai_class_spec_t *cs = &pkg.classes[i];
        cs->tensor_index = i;
        if (rb_speech_get_class_info((int)i, cs->name, sizeof(cs->name), &is_bg, rgb, &rgb_v) != 0) {
            snprintf(cs->name, sizeof(cs->name), "cls_%u", (unsigned)i);
        }
        memcpy(cs->class_id, cs->name, sizeof(cs->class_id));
        memcpy(cs->display_label, cs->name, sizeof(cs->display_label));
        cs->role = is_bg ? RB_AI_ROLE_BACKGROUND : RB_AI_ROLE_COMMAND;
        cs->policy = is_bg ? RB_AI_POLICY_RESULT_ONLY : RB_AI_POLICY_SPEECH_UTTERANCE;
        cs->threshold = 0.55f;
        cs->cooldown_ms = 700;
        memcpy(cs->color_rgb, rgb, 3);
        cs->color_valid = (rgb_v != 0);
    }

    rb_ai_config_t acfg = {
        .struct_size = sizeof(acfg), .modality = RB_AI_MODALITY_KWS, .async_dispatch = true,
    };
    rb_ai_sub_t *sub = NULL;
    if (rb_ai_create(&acfg, &g_ai) != ESP_OK || rb_ai_load_embedded(g_ai, &pkg) != ESP_OK ||
        rb_ai_on_result(g_ai, on_speech_ev, NULL, &sub) != ESP_OK || rb_ai_start(g_ai) != ESP_OK) {
        printf("Speech AI init failed.\n");
        return;
    }
    rb_speech_set_result_cb(on_speech_scores, NULL);
    (void)rb_speech_set_enabled(1);

    int16_t pcm[320 * 2];
    uint32_t tick = 0;
    while (1) {
        size_t got = bsp_audio_read(pcm, 320);
        if (got > 0) {
            (void)rb_speech_feed_pcm(pcm, got);
        }
        if (has_gfx && (tick % 10u) == 0u) {
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
            rbgfx_text_scaled(&gfx, 14, 15, "16 Speech AI", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
            if (g_has_ev) {
                rb_ai_event_t ev = g_last_ev;
                rbgfx_text_fmt(&gfx, 12, 48, RBGFX_CYAN, RBGFX_BLACK,
                               "Keyword: %-10s (%.0f%%)", ev.class_name, (double)(ev.score * 100.0f));
                for (uint8_t i = 0; i < ev.class_count && i < 6; i++) {
                    int y = 74 + i * 26;
                    uint16_t bw = (uint16_t)(ev.scores[i] * 170.0f);
                    rbgfx_text_fmt(&gfx, 12, y, RBGFX_WHITE, RBGFX_BLACK, "%-9s %3.0f%%",
                                   pkg.classes[i].name, (double)(ev.scores[i] * 100.0f));
                    rbgfx_fill_rect(&gfx, 130, y + 2, 170, 12, RBGFX_RGB(40, 44, 52));
                    if (bw > 0) {
                        rbgfx_fill_rect(&gfx, 130, y + 2, bw, 12,
                                        (i == ev.tensor_index) ? RBGFX_GREEN : RBGFX_CYAN);
                    }
                }
            } else {
                rbgfx_text(&gfx, 12, 60, "Listening on microphone (16 kHz)...", RBGFX_YELLOW, RBGFX_BLACK);
            }
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
