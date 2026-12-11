/*
 * 04-audio-generator — ROBOTOS Firmware Workshop (Level 1)
 *
 * Demonstrates:
 *   1. Audio DAC/codec initialization via bsp_audio_init() and bsp_audio_volume()
 *   2. Generating 16 kHz interleaved stereo int16 PCM sine waves
 *   3. Selecting frequencies (220, 440, 660, 880 Hz) and Mute via LCD touch
 */
#include <math.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb_button.h"
#include "rb_label.h"
#include "rb_screen.h"

#define SAMPLE_RATE_HZ 16000
#define CHUNK_FRAMES   256

static const float k_freqs[4] = { 220.0f, 440.0f, 660.0f, 880.0f };
static const char *k_freq_names[4] = { "220 Hz", "440 Hz", "660 Hz", "880 Hz" };

static volatile int   g_freq_idx = 1;
static volatile int   g_playing  = 0;
static rb_label_t     g_status_lbl;
static rb_button_t    g_btns[5];

static void refresh_ui_buttons(void) {
    for (int i = 0; i < 4; i++) {
        rb_button_set_style(&g_btns[i], (i == g_freq_idx) ? RB_STYLE_PRIMARY : RB_STYLE_SECONDARY);
        rb_button_redraw(&g_btns[i]);
    }
    rb_button_set_label(&g_btns[4], g_playing ? "MUTE" : "PLAY TONE");
    rb_button_set_style(&g_btns[4], g_playing ? RB_STYLE_DANGER : RB_STYLE_SUCCESS);
    rb_button_redraw(&g_btns[4]);
    rb_label_printf(&g_status_lbl, "Freq: %s  State: %s",
                    k_freq_names[g_freq_idx], g_playing ? "PLAYING" : "MUTED");
}

static void on_btn_event(rb_button_t *btn, rb_button_event_t ev, void *user) {
    if (ev != RB_BUTTON_EV_CLICK) return;
    int id = (int)(intptr_t)user;
    if (id >= 0 && id < 4) {
        g_freq_idx = id;
        g_playing = 1;
        printf("AUDIO freq=%s playing=1\n", k_freq_names[id]);
    } else if (id == 4) {
        g_playing = !g_playing;
        printf("AUDIO playing=%d\n", g_playing);
    }
    (void)btn;
    refresh_ui_buttons();
}

static void audio_task(void *arg) {
    (void)arg;
    int16_t pcm[CHUNK_FRAMES * 2];
    float phase = 0.0f;
    const float two_pi = 6.2831853f;

    while (1) {
        if (!g_playing) {
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }
        float freq = k_freqs[g_freq_idx];
        float step = two_pi * freq / (float)SAMPLE_RATE_HZ;
        for (int i = 0; i < CHUNK_FRAMES; i++) {
            /* Safe classroom amplitude (~20% of full scale) */
            int16_t s = (int16_t)(sinf(phase) * 6500.0f);
            pcm[i * 2]     = s;
            pcm[i * 2 + 1] = s;
            phase += step;
            if (phase >= two_pi) phase -= two_pi;
        }
        (void)bsp_audio_write(pcm, CHUNK_FRAMES);
    }
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();
    if (bsp_audio_init() != 0) {
        printf("bsp_audio_init failed on %s\n", bsp_hw_model());
        return;
    }
    bsp_audio_volume(35);

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) {
        printf("Display open failed\n");
        return;
    }

    rbgfx_fill(&disp.gfx, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 10, 4, "04 Audio Gen", RBGFX_GRAY, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 232, 4, "16 kHz PCM", RBGFX_RGB(120, 130, 145), RBGFX_BLACK);
    rbgfx_hline(&disp.gfx, 10, 22, 300, RBGFX_RGB(34, 42, 56));

    rb_label_init(&g_status_lbl);
    g_status_lbl.base.disp = &disp;
    g_status_lbl.base.visible = 1;
    g_status_lbl.base.rect = (rb_rect_t){ 10, 28, 300, 32 };
    rb_label_set_align(&g_status_lbl, RB_LABEL_ALIGN_CENTER);
    (void)rb_label_apply_geometry(&g_status_lbl);

    for (int i = 0; i < 4; i++) {
        rb_button_init(&g_btns[i]);
        g_btns[i].base.disp = &disp;
        g_btns[i].base.visible = 1;
        g_btns[i].base.rect = (rb_rect_t){ (int16_t)(10 + i * 77), 68, 70, 72 };
        rb_button_set_full_cell(&g_btns[i], 1);
        rb_button_set_label(&g_btns[i], k_freq_names[i]);
        rb_button_set_on_event(&g_btns[i], on_btn_event, (void *)(intptr_t)i);
        (void)rb_button_apply_geometry(&g_btns[i]);
    }

    rb_button_init(&g_btns[4]);
    g_btns[4].base.disp = &disp;
    g_btns[4].base.visible = 1;
    g_btns[4].base.rect = (rb_rect_t){ 10, 150, 300, 78 };
    rb_button_set_full_cell(&g_btns[4], 1);
    rb_button_set_on_event(&g_btns[4], on_btn_event, (void *)(intptr_t)4);
    (void)rb_button_apply_geometry(&g_btns[4]);

    refresh_ui_buttons();
    rb_display_flush(&disp);

    xTaskCreate(audio_task, "audio_gen", 4096, NULL, 5, NULL);
    printf("04-audio-generator ready. Tap PLAY TONE or a frequency.\n");

    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            for (int i = 0; i < 5; i++) {
                (void)rb_button_feed_touch(&g_btns[i], &smp);
            }
            rb_display_flush(&disp);
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}
