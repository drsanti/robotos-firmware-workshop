/*
 * 16-speech-ai-inference — ROBOTOS Firmware Workshop (Level 4, ES3C28P)
 *
 * Demonstrates:
 *   1. High-level rb_ai_service_t for Speech AI (16 kHz microphone, DS-CNN KWS,
 *      dynamic class metadata discovery, and full score vectors in librobotos_ai.a)
 *   2. Real-time microphone VU meter (dBFS + peak bar) via rb_ai_service_get_audio_level()
 *   3. Displaying recognized keyword, confidence, and full score bars on LCD
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "robotos_ai.h"
#include "robotos_ai_service.h"
#include "robotos_speech.h"
#include "ui/display.h"
#include "ui/gfx.h"

static rb_ai_service_t *g_svc = NULL;
static rb_ai_event_t    g_last_ev;
static volatile int     g_has_ev = 0;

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

    rb_ai_service_config_t cfg = {
        .struct_size = sizeof(cfg),
        .modality = RB_AI_MODALITY_KWS,
        .mic_gain_pct = 75,
    };
    rb_ai_sub_t *sub = NULL;
    if (rb_ai_service_create(&cfg, &g_svc) != ESP_OK ||
        rb_ai_on_result(rb_ai_service_get_ai(g_svc), on_speech_ev, NULL, &sub) != ESP_OK ||
        rb_ai_service_start(g_svc) != ESP_OK) {
        printf("Speech AI init failed.\n");
        return;
    }

    rb_ai_model_package_t pkg = {0};
    (void)rb_ai_get_active_package(rb_ai_service_get_ai(g_svc), &pkg);
    printf("16-speech-ai-inference started (classes=%u model=%s)\n",
           (unsigned)pkg.class_count, pkg.model_id);

    uint32_t tick = 0;
    while (1) {
        float dbfs = -96.0f, peak = 0.0f;
        (void)rb_ai_service_get_audio_level(g_svc, &dbfs, &peak);

        if ((tick % 20u) == 0u) {
            rb_speech_snapshot_t snap = {0};
            rb_speech_get_snapshot(&snap);
            printf("MIC dbfs=%.1f peak=%.3f ready=%u armed=%u inf=%lu drop=%lu\n",
                   (double)dbfs, (double)peak,
                   (unsigned)snap.ready, (unsigned)snap.armed,
                   (unsigned long)snap.inferences, (unsigned long)snap.dropped);
        }

        if (has_gfx) {
            uint16_t card_bg = RBGFX_RGB(16, 22, 32);
            uint16_t muted   = RBGFX_RGB(130, 140, 155);
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_text(&gfx, 10, 4, "16 Speech AI", RBGFX_GRAY, RBGFX_BLACK);
            rbgfx_text(&gfx, 222, 4, "16kHz  KWS", muted, RBGFX_BLACK);

            if (g_has_ev) {
                rb_ai_event_t ev = g_last_ev;
                uint16_t hero_bg = (strcmp(ev.class_id, "red") == 0) ? RBGFX_RGB(184, 44, 44)
                                 : (strcmp(ev.class_id, "green") == 0) ? RBGFX_RGB(34, 148, 70)
                                 : (strcmp(ev.class_id, "blue") == 0) ? RBGFX_RGB(38, 112, 210)
                                 : RBGFX_RGB(36, 44, 58);
                rbgfx_fill_round_rect(&gfx, 8, 24, disp->res.width - 16, 46, 8, hero_bg);
                char hdr[32];
                snprintf(hdr, sizeof(hdr), "%.10s (%.0f%%)", ev.class_name, (double)(ev.score * 100.0f));
                rbgfx_text_scaled(&gfx, 18, 31, hdr, RBGFX_WHITE, hero_bg, 2);

                rbgfx_fill_round_rect(&gfx, 8, 76, disp->res.width - 16, 114, 8, card_bg);
                for (uint8_t i = 0; i < ev.class_count && i < 4; i++) {
                    int y = 84 + i * 26;
                    uint16_t bw = (uint16_t)(ev.scores[i] * 170.0f);
                    rbgfx_text_fmt(&gfx, 16, y, (i == ev.tensor_index) ? RBGFX_WHITE : muted, card_bg,
                                   "%-8.8s %3.0f%%", pkg.classes[i].name, (double)(ev.scores[i] * 100.0f));
                    rbgfx_fill_round_rect(&gfx, 128, y + 1, 172, 13, 4, RBGFX_RGB(34, 40, 52));
                    if (bw > 4) {
                        rbgfx_fill_round_rect(&gfx, 128, y + 1, bw, 13, 4,
                                              (i == ev.tensor_index) ? RBGFX_GREEN : RBGFX_CYAN);
                    }
                }
            } else {
                uint16_t wait_bg = RBGFX_RGB(36, 44, 58);
                rbgfx_fill_round_rect(&gfx, 8, 24, disp->res.width - 16, 46, 8, wait_bg);
                rbgfx_text_scaled(&gfx, 18, 31, "LISTENING", RBGFX_WHITE, wait_bg, 2);

                rbgfx_fill_round_rect(&gfx, 8, 76, disp->res.width - 16, 114, 8, card_bg);
                for (uint8_t i = 0; i < pkg.class_count && i < 4; i++) {
                    int y = 84 + i * 26;
                    rbgfx_text_fmt(&gfx, 16, y, muted, card_bg, "%-8.8s   0%%", pkg.classes[i].name);
                    rbgfx_fill_round_rect(&gfx, 128, y + 1, 172, 13, 4, RBGFX_RGB(56, 62, 72));
                }
            }

            /* Segmented VU Meter Infographic at bottom */
            float norm = (dbfs + 60.0f) / 60.0f;
            if (norm < 0.0f) norm = 0.0f;
            if (norm > 1.0f) norm = 1.0f;
            rbgfx_fill_round_rect(&gfx, 8, 196, disp->res.width - 16, 38, 8, card_bg);
            rbgfx_text_fmt(&gfx, 16, 207, muted, card_bg, "VU%4.0fdB", (double)dbfs);
            int segs = (int)(norm * 20.0f + 0.5f);
            for (int s = 0; s < 20; s++) {
                uint16_t sx = (uint16_t)(90 + s * 11);
                uint16_t col = (s < segs)
                    ? ((s < 12) ? RBGFX_GREEN : ((s < 17) ? RBGFX_YELLOW : RBGFX_RED))
                    : RBGFX_RGB(34, 40, 52);
                rbgfx_fill_round_rect(&gfx, sx, 203, 8, 24, 2, col);
            }

            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
