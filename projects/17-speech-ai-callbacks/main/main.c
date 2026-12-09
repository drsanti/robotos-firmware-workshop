/*
 * 17-speech-ai-callbacks — ROBOTOS Firmware Workshop (Level 4, ES3C28P)
 *
 * Demonstrates:
 *   1. High-level rb_ai_service_t + dynamic class-ID callback registration (rb_ai_on_class_id)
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
#include "robotos_ai_service.h"
#include "ui/display.h"
#include "ui/gfx.h"

static rb_ai_service_t  *g_svc = NULL;
static volatile uint8_t  g_r = 0, g_g = 32, g_b = 64;
static volatile uint8_t  g_beep_req = 0;
static volatile uint32_t g_hits = 0;
static char              g_last_cmd[32] = "waiting";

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

    if (!(bsp_caps() & BOARD_CAP_MIC)) {
        if (has_gfx) {
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_text(&gfx, 12, 40, "No MIC on this board (use es3c28p)", RBGFX_RED, RBGFX_BLACK);
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        return;
    }

    rb_ai_service_config_t cfg = {
        .struct_size = sizeof(cfg),
        .modality = RB_AI_MODALITY_KWS,
        .mic_gain_pct = 75,
    };
    if (rb_ai_service_create(&cfg, &g_svc) != ESP_OK) return;

    rb_ai_t *ai = rb_ai_service_get_ai(g_svc);
    rb_ai_model_package_t pkg = {0};
    (void)rb_ai_get_active_package(ai, &pkg);
    for (uint8_t i = 0; i < pkg.class_count; i++) {
        if (pkg.classes[i].role == RB_AI_ROLE_COMMAND) {
            rb_ai_sub_t *sub = NULL;
            (void)rb_ai_on_class_id(ai, pkg.classes[i].class_id, on_keyword_cb, NULL, &sub);
        }
    }
    if (rb_ai_service_start(g_svc) != ESP_OK) return;
    xTaskCreate(audio_task, "sp_audio", 4096, NULL, 5, NULL);

    while (1) {
        if (has_gfx) {
            uint16_t swatch = RBGFX_RGB(g_r ? 200 : 28, g_g ? 180 : 34, g_b ? 220 : 44);
            uint16_t mini_bg = RBGFX_RGB(22, 28, 38);
            uint16_t muted   = RBGFX_RGB(130, 140, 155);
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_text(&gfx, 10, 4, "17 Speech Callbacks", RBGFX_GRAY, RBGFX_BLACK);
            rbgfx_text(&gfx, 254, 4, "RGB LED", muted, RBGFX_BLACK);

            rbgfx_fill_round_rect(&gfx, 8, 24, disp->res.width - 16, 120, 10, swatch);
            rbgfx_text_scaled(&gfx, 24, 56, g_last_cmd, RBGFX_WHITE, swatch, 2);
            rbgfx_text(&gfx, 24, 104, "Speak: red / green / blue", RBGFX_WHITE, swatch);

            const char *lbls[3] = { "RGB", "HITS", "AUDIO" };
            uint16_t cols[3] = { RBGFX_CYAN, RBGFX_GREEN, RBGFX_YELLOW };
            for (int i = 0; i < 3; i++) {
                uint16_t cx = (uint16_t)(8 + i * 104);
                rbgfx_fill_round_rect(&gfx, cx, 152, 96, 78, 6, mini_bg);
                rbgfx_fill_rect(&gfx, cx + 4, 152, 88, 4, cols[i]);
                rbgfx_text(&gfx, cx + 10, 164, lbls[i], muted, mini_bg);
                if (i == 0)      rbgfx_text_fmt(&gfx, cx + 10, 190, RBGFX_WHITE, mini_bg, "%u,%u,%u", (unsigned)g_r, (unsigned)g_g, (unsigned)g_b);
                else if (i == 1) rbgfx_text_fmt(&gfx, cx + 10, 190, RBGFX_WHITE, mini_bg, "%lu", (unsigned long)g_hits);
                else             rbgfx_text(&gfx, cx + 10, 190, "880 Hz", RBGFX_WHITE, mini_bg);
            }
            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
