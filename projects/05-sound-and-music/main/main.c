/*
 * 05-sound-and-music — ROBOTOS Firmware Workshop (Level 1)
 *
 * Demonstrates:
 *   1. SDK sound DSP chain: rb_sfx_vco_t -> rb_sfx_adsr_t -> rb_sfx_pcm16()
 *   2. Sequenced note playback with ADSR envelopes
 *   3. Touch-triggered sound effects (Melody, Chime, Laser, Alert)
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "middleware/rb_sfx.h"
#include "rb_button.h"
#include "rb_label.h"
#include "rb_screen.h"

#define CHUNK_FRAMES 256

static const float k_melody_hz[8] = {
    261.63f, 329.63f, 392.00f, 523.25f,
    392.00f, 440.00f, 493.88f, 523.25f
};

static volatile int g_request = 0; /* 1=Melody, 2=Chime, 3=Laser, 4=Alert */
static rb_label_t   g_status;
static rb_button_t  g_btns[4];

static void play_tone_adsr(float start_hz, float end_hz, uint32_t ms, rb_wave_shape_t shape) {
    rb_sfx_vco_t vco;
    rb_sfx_adsr_t env;
    rb_sfx_vco_init(&vco, &(rb_sfx_vco_cfg_t){
        .freq_hz = start_hz,
        .amplitude = 0.25f,
        .shape = shape,
    });
    rb_sfx_adsr_init(&env, &(rb_sfx_adsr_cfg_t){
        .attack_ms = 12,
        .decay_ms = 60,
        .sustain = 0.6f,
        .release_ms = 60,
    });
    const rb_sfx_stage_t chain[2] = {
        { &vco, rb_sfx_vco_apply },
        { &env, rb_sfx_adsr_apply },
    };
    const uint32_t total_samples = (uint32_t)((RB_SFX_FS * (float)ms) / 1000.0f);
    const uint32_t gate_off_at = (total_samples * 3u) / 4u;
    int16_t pcm[CHUNK_FRAMES * 2];

    rb_sfx_adsr_gate(&env, 1);
    uint32_t done = 0;
    while (done < total_samples) {
        uint32_t n = total_samples - done;
        if (n > CHUNK_FRAMES) n = CHUNK_FRAMES;
        for (uint32_t i = 0; i < n; i++) {
            uint32_t idx = done + i;
            if (idx == gate_off_at) rb_sfx_adsr_gate(&env, 0);
            if (end_hz != start_hz) {
                float t = (float)idx / (float)total_samples;
                rb_sfx_vco_set_freq(&vco, start_hz + (end_hz - start_hz) * t);
            }
            int16_t s = rb_sfx_pcm16(rb_sfx_chain(chain, 2, 0.0f));
            pcm[i * 2] = s;
            pcm[i * 2 + 1] = s;
        }
        (void)bsp_audio_write(pcm, n);
        done += n;
    }
}

static void synth_task(void *arg) {
    (void)arg;
    while (1) {
        int req = g_request;
        if (req == 0) {
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }
        g_request = 0;
        if (req == 1) {
            for (int i = 0; i < 8; i++) {
                play_tone_adsr(k_melody_hz[i], k_melody_hz[i], 180, RB_WAVE_SHAPE_TRIANGLE);
            }
        } else if (req == 2) {
            play_tone_adsr(523.25f, 523.25f, 120, RB_WAVE_SHAPE_SIN);
            play_tone_adsr(659.25f, 659.25f, 120, RB_WAVE_SHAPE_SIN);
            play_tone_adsr(783.99f, 783.99f, 220, RB_WAVE_SHAPE_SIN);
        } else if (req == 3) {
            play_tone_adsr(960.0f, 180.0f, 220, RB_WAVE_SHAPE_SQUARE);
        } else if (req == 4) {
            play_tone_adsr(880.0f, 880.0f, 110, RB_WAVE_SHAPE_SQUARE);
            play_tone_adsr(660.0f, 660.0f, 110, RB_WAVE_SHAPE_SQUARE);
            play_tone_adsr(880.0f, 880.0f, 140, RB_WAVE_SHAPE_SQUARE);
        }
    }
}

static void on_fx_btn(rb_button_t *btn, rb_button_event_t ev, void *user) {
    (void)btn;
    if (ev != RB_BUTTON_EV_CLICK) return;
    int id = (int)(intptr_t)user;
    static const char *names[4] = { "Melody", "Chime", "Laser", "Alert" };
    g_request = id + 1;
    rb_label_printf(&g_status, "Playing: %s", names[id]);
    printf("SFX trigger=%s\n", names[id]);
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();
    if (bsp_audio_init() != 0) {
        printf("Audio init failed\n");
        return;
    }
    bsp_audio_volume(38);

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) return;
    rb_screen_t scr;
    rb_layout_t root, grid;
    rb_label_t title;

    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 3, 1, 8);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "05 Sound & Music");
    rb_layout_add(&root, &title.base);

    rb_label_init(&g_status);
    rb_label_set_align(&g_status, RB_LABEL_ALIGN_CENTER);
    rb_label_set_text(&g_status, "Tap an effect or Melody");
    rb_layout_add(&root, &g_status.base);

    rb_layout_init(&grid, &scr, RB_LAYOUT_GRID, 2, 2, 8);
    const char *labels[4] = { "Melody", "Chime", "Laser", "Alert" };
    const rb_style_t styles[4] = { RB_STYLE_PRIMARY, RB_STYLE_SUCCESS, RB_STYLE_WARNING, RB_STYLE_DANGER };
    for (int i = 0; i < 4; i++) {
        rb_button_init(&g_btns[i]);
        rb_button_set_label(&g_btns[i], labels[i]);
        rb_button_set_style(&g_btns[i], styles[i]);
        rb_button_set_on_event(&g_btns[i], on_fx_btn, (void *)(intptr_t)i);
        rb_layout_add(&grid, &g_btns[i].base);
    }
    rb_layout_add(&root, &grid.base);

    rb_screen_reflow(&scr);
    rb_display_flush(&disp);

    xTaskCreate(synth_task, "sfx_synth", 4096, NULL, 5, NULL);
    g_request = 1; /* Play welcome melody on boot */

    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            for (int i = 0; i < 4; i++) {
                (void)rb_button_feed_touch(&g_btns[i], &smp);
            }
            rb_display_flush(&disp);
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}
