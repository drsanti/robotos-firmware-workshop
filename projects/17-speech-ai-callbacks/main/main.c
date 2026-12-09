/*
 * 17-speech-ai-callbacks — ROBOTOS Firmware Workshop (Level 4, ES3C28P)
 *
 * Demonstrates:
 *   1. Dynamic class discovery + class-ID callback registration (rb_ai_on_class_id)
 *   2. Real LCD color banner, audio chime, and RGB LED control on keyword events
 *   3. Supports active trained KWS classes (e.g. red/green/blue/off or start/stop/next)
 */
#include <math.h>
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

static rb_ai_t          *g_ai = NULL;
static rb_mic_t          g_mic;
static volatile uint8_t  g_r = 0, g_g = 32, g_b = 64;
static volatile uint8_t  g_beep_req = 0;
static volatile uint32_t g_hits = 0;
static char              g_last_cmd[32] = "waiting";

static void on_speech_scores(void *user, const float *scores, uint8_t class_count,
                             uint16_t class_id, const char *label,
                             uint32_t invoke_ms, uint8_t alert) {
    (void)user; (void)class_id; (void)label; (void)alert;
    if (g_ai && scores && class_count > 0) {
        (void)rb_ai_feed_scores(g_ai, bsp_mono_ns(), RB_AI_CLOCK_MONOTONIC_NS,
                                scores, class_count, 0u, invoke_ms * 1000u, true);
    }
}

static void on_keyword_cb(const rb_ai_event_t *ev, void *user) {
    (void)user;
    if (ev->kind != RB_AI_EVENT_RECOGNITION && ev->kind != RB_AI_EVENT_ENTER) return;
    g_hits++;
    snprintf(g_last_cmd, sizeof(g_last_cmd), "%s", ev->class_id);
    g_beep_req = 1;

    if (strcmp(ev->class_id, "red") == 0 || strcmp(ev->class_id, "stop") == 0) {
        g_r = 128; g_g = 0; g_b = 0;
    } else if (strcmp(ev->class_id, "green") == 0 || strcmp(ev->class_id, "start") == 0) {
        g_r = 0; g_g = 128; g_b = 0;
    } else if (strcmp(ev->class_id, "blue") == 0 || strcmp(ev->class_id, "next") == 0) {
        g_r = 0; g_g = 0; g_b = 128;
    } else if (strcmp(ev->class_id, "off") == 0) {
        g_r = 0; g_g = 0; g_b = 0;
    } else {
        g_r = 64; g_g = 64; g_b = 0;
    }
    bsp_led_rgb(g_r, g_g, g_b);
    printf("SPEECH_CB id=%s score=%.3f rgb=(%u,%u,%u) hits=%lu\n",
           ev->class_id, (double)ev->score, (unsigned)g_r, (unsigned)g_g, (unsigned)g_b, (unsigned long)g_hits);
}

static void audio_task(void *arg) {
    (void)arg;
    if (bsp_audio_init() != 0) { vTaskDelete(NULL); return; }
    bsp_audio_volume(30);
    int16_t pcm[256 * 2];
    const float step = 6.2831853f * 880.0f / 16000.0f;
    while (1) {
        if (g_beep_req) {
            g_beep_req = 0;
            float ph = 0.0f;
            for (int b = 0; b < 3; b++) {
                for (int i = 0; i < 256; i++) {
                    int16_t s = (int16_t)(sinf(ph) * 4800.0f);
                    pcm[i * 2] = s; pcm[i * 2 + 1] = s;
                    ph += step;
                }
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
    if (rb_speech_init(&(rb_speech_config_t){ .node = NULL, .mic = &g_mic }) != 0) return;

    uint8_t digest[32] = {0}, n_cls = 0;
    uint32_t gen = 0;
    (void)rb_speech_get_model_identity(digest, &gen, &n_cls);
    if (n_cls == 0 || n_cls > RB_AI_MAX_CLASSES) n_cls = 6;

    rb_ai_model_package_t pkg = {
        .struct_size = sizeof(pkg), .format_version = 1,
        .model_id = "speech-cb", .model_version = "1.0.0",
        .modality = RB_AI_MODALITY_KWS, .feature_profile = "kws_fft_mel_v1",
        .sample_rate_hz = 16000, .hop_ms = 20, .smoothing_window = 1,
        .default_threshold = 0.58f, .allow_no_background_oneshot = true,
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
        cs->threshold = 0.58f;
        cs->cooldown_ms = 700;
    }

    rb_ai_config_t acfg = { .struct_size = sizeof(acfg), .modality = RB_AI_MODALITY_KWS, .async_dispatch = true };
    if (rb_ai_create(&acfg, &g_ai) != ESP_OK || rb_ai_load_embedded(g_ai, &pkg) != ESP_OK) return;
    for (uint8_t i = 0; i < n_cls; i++) {
        if (pkg.classes[i].role == RB_AI_ROLE_COMMAND) {
            rb_ai_sub_t *sub = NULL;
            (void)rb_ai_on_class_id(g_ai, pkg.classes[i].class_id, on_keyword_cb, NULL, &sub);
        }
    }
    if (rb_ai_start(g_ai) != ESP_OK) return;
    rb_speech_set_result_cb(on_speech_scores, NULL);
    (void)rb_speech_set_enabled(1);
    xTaskCreate(audio_task, "sp_audio", 4096, NULL, 5, NULL);

    int16_t pcm[320 * 2];
    uint32_t tick = 0;
    while (1) {
        size_t got = bsp_audio_read(pcm, 320);
        if (got > 0) { (void)rb_speech_feed_pcm(pcm, got); }
        if (has_gfx && (tick % 10u) == 0u) {
            uint16_t swatch = RBGFX_RGB(g_r ? 220 : 20, g_g ? 220 : 20, g_b ? 220 : 20);
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
            rbgfx_text_scaled(&gfx, 12, 15, "17 Speech Callbacks", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
            rbgfx_fill_round_rect(&gfx, 16, 56, disp->res.width - 32, 70, 10, swatch);
            rbgfx_text_scaled(&gfx, 28, 80, g_last_cmd, RBGFX_WHITE, swatch, 2);
            rbgfx_text_fmt(&gfx, 16, 146, RBGFX_CYAN, RBGFX_BLACK,
                           "RGB=(%u,%u,%u)  Hits=%lu", (unsigned)g_r, (unsigned)g_g, (unsigned)g_b, (unsigned long)g_hits);
            rbgfx_text(&gfx, 16, 174, "Speak a trained keyword (red/green/blue/off)", RBGFX_GRAY, RBGFX_BLACK);
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
