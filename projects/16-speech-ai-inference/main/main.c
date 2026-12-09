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

    if (has_gfx) {
        rbgfx_fill(&gfx, RBGFX_BLACK);
        rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
        rbgfx_text_scaled(&gfx, 14, 15, "16 Speech AI", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
        bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
    }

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
            rbgfx_fill_rect(&gfx, 0, 44, disp->res.width, disp->res.height - 44, RBGFX_BLACK);
            if (g_has_ev) {
                rb_ai_event_t ev = g_last_ev;
                rbgfx_text_fmt(&gfx, 12, 48, RBGFX_CYAN, RBGFX_BLACK,
                               "Keyword: %-10s (%.0f%%)", ev.class_name, (double)(ev.score * 100.0f));
                for (uint8_t i = 0; i < ev.class_count && i < 4; i++) {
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
                rbgfx_text(&gfx, 12, 48, "Listening on microphone (16 kHz)...", RBGFX_YELLOW, RBGFX_BLACK);
                for (uint8_t i = 0; i < pkg.class_count && i < 4; i++) {
                    int y = 74 + i * 26;
                    rbgfx_text_fmt(&gfx, 12, y, RBGFX_GRAY, RBGFX_BLACK, "%-9s   0%%",
                                   pkg.classes[i].name);
                    rbgfx_fill_rect(&gfx, 130, y + 2, 170, 12, RBGFX_RGB(60, 64, 72));
                }
            }

            /* VU Meter bar at bottom */
            float norm = (dbfs + 60.0f) / 60.0f;
            if (norm < 0.0f) norm = 0.0f;
            if (norm > 1.0f) norm = 1.0f;
            uint16_t vu_w = (uint16_t)(norm * 200.0f);
            uint16_t vu_col = (dbfs > -12.0f) ? RBGFX_RED : ((dbfs > -30.0f) ? RBGFX_GREEN : RBGFX_CYAN);
            rbgfx_text_fmt(&gfx, 12, 206, RBGFX_GRAY, RBGFX_BLACK, "VU %4.0fdB", (double)dbfs);
            rbgfx_fill_rect(&gfx, 100, 208, 200, 14, RBGFX_RGB(40, 44, 52));
            if (vu_w > 0) {
                rbgfx_fill_rect(&gfx, 100, 208, vu_w, 14, vu_col);
            }

            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
