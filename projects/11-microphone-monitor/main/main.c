/*
 * 11-microphone-monitor — ROBOTOS Firmware Workshop (Level 3, ES3C28P)
 *
 * Demonstrates:
 *   1. Checking BOARD_CAP_MIC and enabling codec ADC capture
 *   2. Reading 16 kHz interleaved stereo int16 PCM via bsp_audio_read()
 *   3. Computing peak, RMS, and dBFS level
 *   4. Visualizing live dBFS meter (rb_vu_t) and waveform (rb_chart_t)
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "ui/display.h"
#include "ui/gfx.h"

#define MIC_FRAMES 256
#define WAVE_PTS   148

static float g_wave_hist[WAVE_PTS];

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    if (!disp || !fb || rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) != 0) {
        printf("Display init failed\n");
        return;
    }

    if (!(bsp_caps() & BOARD_CAP_MIC)) {
        rbgfx_fill(&gfx, RBGFX_BLACK);
        rbgfx_text_fmt(&gfx, 16, 110, RBGFX_RED, RBGFX_BLACK,
                       "No MIC on %s (flash to es3c28p)", bsp_hw_model());
        bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        printf("Board '%s' has no microphone; flash to es3c28p.\n", bsp_hw_model());
        return;
    }

    if (bsp_audio_init() != 0) {
        rbgfx_fill(&gfx, RBGFX_BLACK);
        rbgfx_text_fmt(&gfx, 16, 110, RBGFX_RED, RBGFX_BLACK,
                       "Audio init failed on %s", bsp_hw_model());
        bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        return;
    }
    (void)bsp_mic_enable(1);
    bsp_mic_gain(75);
    bsp_mic_mute(0);

    int16_t pcm[MIC_FRAMES * 2];
    uint32_t tick = 0;
    float peak_hold_norm = 0.0f;
    size_t wave_head = 0;

    while (1) {
        size_t got = bsp_audio_read(pcm, MIC_FRAMES);
        int32_t peak = 0;
        float rms = 0.0f, dbfs = -90.0f;

        if (got > 0) {
            double sum_sq = 0.0;
            for (size_t i = 0; i < got; i++) {
                int32_t s = pcm[i * 2];
                int32_t a = s < 0 ? -s : s;
                if (a > peak) peak = a;
                sum_sq += (double)s * (double)s;
            }
            rms = (float)sqrt(sum_sq / (double)got);
            dbfs = (rms > 1.0f) ? (20.0f * log10f(rms / 32768.0f)) : -90.0f;

            for (size_t i = 0; i < got; i += 16) {
                float norm = (float)pcm[i * 2] / 8192.0f; /* 4x visual gain for clear waveform */
                if (norm > 1.0f) norm = 1.0f;
                if (norm < -1.0f) norm = -1.0f;
                g_wave_hist[wave_head] = norm;
                wave_head = (wave_head + 1u) % WAVE_PTS;
            }
            if ((tick % 25u) == 0u) {
                printf("MIC peak=%ld rms=%.0f dbfs=%.1f\n",
                       (long)peak, (double)rms, (double)dbfs);
            }
        }

        float vu_norm = (dbfs + 60.0f) / 60.0f;
        if (vu_norm < 0.0f) vu_norm = 0.0f;
        if (vu_norm > 1.0f) vu_norm = 1.0f;
        if (vu_norm > peak_hold_norm) peak_hold_norm = vu_norm;
        else peak_hold_norm *= 0.94f;

        uint16_t card_bg = RBGFX_RGB(16, 22, 32);
        uint16_t mini_bg = RBGFX_RGB(22, 28, 38);
        uint16_t muted   = RBGFX_RGB(130, 140, 155);

        rbgfx_fill(&gfx, RBGFX_BLACK);
        rbgfx_text(&gfx, 10, 4, "11 Mic Monitor", RBGFX_GRAY, RBGFX_BLACK);
        rbgfx_text(&gfx, 260, 4, "16 kHz", muted, RBGFX_BLACK);

        /* Hero 1: Waveform Oscilloscope Infographic */
        rbgfx_fill_round_rect(&gfx, 8, 24, disp->res.width - 16, 114, 8, card_bg);
        rbgfx_hline(&gfx, 14, 81, disp->res.width - 28, RBGFX_RGB(38, 48, 64));
        for (int i = 1; i < WAVE_PTS; i++) {
            float v0 = g_wave_hist[(wave_head + (size_t)(i - 1)) % WAVE_PTS];
            float v1 = g_wave_hist[(wave_head + (size_t)i) % WAVE_PTS];
            int16_t x0 = (int16_t)(14 + (i - 1) * 2);
            int16_t x1 = (int16_t)(14 + i * 2);
            int16_t y0 = (int16_t)(81 - (int16_t)(v0 * 48.0f));
            int16_t y1 = (int16_t)(81 - (int16_t)(v1 * 48.0f));
            rbgfx_line(&gfx, x0, y0, x1, y1, 2, RBGFX_CYAN);
        }

        /* Hero 2: 24-Segment VU Meter Infographic */
        rbgfx_fill_round_rect(&gfx, 8, 144, disp->res.width - 16, 42, 8, card_bg);
        rbgfx_text(&gfx, 16, 157, "VU", RBGFX_GRAY, card_bg);
        int active_segs = (int)(vu_norm * 24.0f + 0.5f);
        int hold_seg = (int)(peak_hold_norm * 23.0f + 0.5f);
        for (int s = 0; s < 24; s++) {
            uint16_t sx = (uint16_t)(44 + s * 11);
            uint16_t col_on = (s < 15) ? RBGFX_GREEN : ((s < 20) ? RBGFX_YELLOW : RBGFX_RED);
            uint16_t col = (s < active_segs) ? col_on : ((s == hold_seg && hold_seg > 0) ? RBGFX_WHITE : RBGFX_RGB(32, 38, 50));
            rbgfx_fill_round_rect(&gfx, sx, 152, 8, 26, 2, col);
        }

        /* Compact Parameter Cards */
        const char *lbls[3] = { "PEAK", "RMS", "dBFS" };
        uint16_t cols[3] = { RBGFX_CYAN, RBGFX_GREEN, RBGFX_YELLOW };
        for (int i = 0; i < 3; i++) {
            uint16_t cx = (uint16_t)(8 + i * 104);
            rbgfx_fill_round_rect(&gfx, cx, 192, 96, 42, 6, mini_bg);
            rbgfx_fill_rect(&gfx, cx + 4, 192, 88, 3, cols[i]);
            rbgfx_text(&gfx, cx + 10, 198, lbls[i], muted, mini_bg);
            if (i == 0)      rbgfx_text_fmt(&gfx, cx + 10, 214, RBGFX_WHITE, mini_bg, "%ld", (long)peak);
            else if (i == 1) rbgfx_text_fmt(&gfx, cx + 10, 214, RBGFX_WHITE, mini_bg, "%.0f", (double)rms);
            else             rbgfx_text_fmt(&gfx, cx + 10, 214, RBGFX_WHITE, mini_bg, "%.1f", (double)dbfs);
        }

        bsp_display_lock();
        rbgfx_flush(&gfx);
        bsp_display_unlock();

        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
