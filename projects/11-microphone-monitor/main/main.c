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
#include "rb_chart.h"
#include "rb_label.h"
#include "rb_screen.h"
#include "rb_vu.h"

#define MIC_FRAMES 256

static float g_wave_hist[180];

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) return;

    rb_screen_t scr;
    rb_layout_t root;
    rb_label_t  title, stats;
    rb_vu_t     vu;
    rb_chart_t  wave;

    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 4, 1, 4);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "11 Mic Monitor");
    rb_layout_add(&root, &title.base);

    rb_label_init(&stats);
    rb_layout_add(&root, &stats.base);

    rb_vu_init(&vu);
    rb_vu_set_scale(&vu, RB_VU_SCALE_DBFS);
    rb_vu_set_label(&vu, "dBFS");
    rb_vu_set_segments(&vu, 24);
    rb_vu_set_zones(&vu, 16, 21);
    rb_layout_add(&root, &vu.base);

    rb_chart_init(&wave);
    rb_chart_set_mode(&wave, RB_CHART_MODE_HISTORY);
    rb_chart_set_history(&wave, g_wave_hist, 180);
    rb_chart_set_channels(&wave, 1);
    rb_chart_set_channel_label(&wave, 0, "pcm");
    rb_chart_set_range(&wave, -1.0f, 1.0f);
    rb_layout_add(&root, &wave.base);

    rb_screen_reflow(&scr);

    if (!(bsp_caps() & BOARD_CAP_MIC)) {
        rb_label_printf(&stats, "No MIC on %s (flash to es3c28p)", bsp_hw_model());
        rb_display_flush(&disp);
        printf("Board '%s' has no microphone; flash to es3c28p.\n", bsp_hw_model());
        return;
    }

    if (bsp_audio_init() != 0) {
        rb_label_printf(&stats, "Audio init failed on %s", bsp_hw_model());
        rb_display_flush(&disp);
        return;
    }
    (void)bsp_mic_enable(1);
    bsp_mic_gain(75);
    bsp_mic_mute(0);

    int16_t pcm[MIC_FRAMES * 2];
    uint32_t tick = 0;
    while (1) {
        size_t got = bsp_audio_read(pcm, MIC_FRAMES);
        if (got > 0) {
            int32_t peak = 0;
            double sum_sq = 0.0;
            for (size_t i = 0; i < got; i++) {
                int32_t s = pcm[i * 2];
                int32_t a = s < 0 ? -s : s;
                if (a > peak) peak = a;
                sum_sq += (double)s * (double)s;
            }
            float rms = (float)sqrt(sum_sq / (double)got);
            float dbfs = (rms > 1.0f) ? (20.0f * log10f(rms / 32768.0f)) : -90.0f;

            rb_vu_set_level(&vu, (uint16_t)rms, (uint16_t)peak);
            for (size_t i = 0; i < got; i += 32) {
                float norm = (float)pcm[i * 2] / 32768.0f;
                rb_chart_push_frame(&wave, &norm, 1);
            }
            if ((tick % 5u) == 0u) {
                rb_label_printf(&stats, "Peak:%5ld  RMS:%5.0f  %.1f dBFS",
                                (long)peak, (double)rms, (double)dbfs);
            }
            if ((tick % 25u) == 0u) {
                printf("MIC peak=%ld rms=%.0f dbfs=%.1f\n",
                       (long)peak, (double)rms, (double)dbfs);
            }
        }
        rb_vu_tick(&vu);
        rb_display_flush(&disp);
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
