/*
 * 12-freertos-multitasking — ROBOTOS Firmware Workshop (Level 3, Both)
 *
 * Demonstrates:
 *   1. Independent hardware ownership:
 *        - sensor_task owns IMU / Mic acquisition
 *        - ui_task     owns LCD & rbgfx/rb_screen (never touched by other tasks)
 *        - audio_task  owns bsp_audio_write()
 *   2. Bounded FreeRTOS queues with non-blocking producer sends & drop accounting
 */
#include <math.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "rb_chart.h"
#include "rb_label.h"
#include "rb_screen.h"

typedef struct {
    float    metric;
    uint32_t seq;
    uint32_t drops;
    uint8_t  alert;
} sensor_sample_t;

static QueueHandle_t g_ui_q = NULL;
static QueueHandle_t g_audio_q = NULL;
static float         g_hist[180];

static void sensor_task(void *arg) {
    (void)arg;
    const uint32_t caps = bsp_caps();
    uint32_t seq = 0, drops = 0;
    uint64_t last_alert_ns = 0;
    int16_t pcm[128 * 2];

    if (caps & BOARD_CAP_MIC) {
        (void)bsp_mic_enable(1);
        bsp_mic_gain(75);
    }

    while (1) {
        float val = 0.0f;
        uint8_t alert = 0;
        if (caps & BOARD_CAP_IMU) {
            float a[3] = {0}, g[3] = {0};
            if (bsp_imu_read(a, g) == 0) {
                float mag = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
                val = fabsf(mag - 9.81f);
                alert = (val > 4.5f) ? 1 : 0;
            }
        } else if (caps & BOARD_CAP_MIC) {
            size_t got = bsp_audio_read(pcm, 128);
            int32_t peak = 0;
            for (size_t i = 0; i < got; i++) {
                int32_t s = pcm[i * 2];
                if (s < 0) s = -s;
                if (s > peak) peak = s;
            }
            val = (float)peak / 1000.0f;
            alert = (peak > 8000) ? 1 : 0;
        } else {
            val = (float)(seq % 20u);
        }

        uint64_t now = bsp_mono_ns();
        if (alert && (now - last_alert_ns) > 1000000000ULL) {
            last_alert_ns = now;
            uint8_t ping = 1;
            (void)xQueueSend(g_audio_q, &ping, 0);
        }

        sensor_sample_t msg = { .metric = val, .seq = ++seq, .drops = drops, .alert = alert };
        if (xQueueSend(g_ui_q, &msg, 0) != pdTRUE) {
            drops++;
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

static void audio_task(void *arg) {
    (void)arg;
    if (bsp_audio_init() != 0) {
        vTaskDelete(NULL);
        return;
    }
    bsp_audio_volume(30);
    int16_t pcm[256 * 2];
    const float step = 6.2831853f * 660.0f / 16000.0f;

    while (1) {
        uint8_t ping = 0;
        if (xQueueReceive(g_audio_q, &ping, portMAX_DELAY) == pdTRUE) {
            float ph = 0.0f;
            for (int b = 0; b < 4; b++) {
                for (int i = 0; i < 256; i++) {
                    int16_t s = (int16_t)(sinf(ph) * 5000.0f);
                    pcm[i * 2] = s;
                    pcm[i * 2 + 1] = s;
                    ph += step;
                }
                (void)bsp_audio_write(pcm, 256);
            }
        }
    }
}

static void ui_task(void *arg) {
    (void)arg;
    rb_display_t disp;
    if (rb_display_open(&disp) != 0) {
        vTaskDelete(NULL);
        return;
    }

    rbgfx_fill(&disp.gfx, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 10, 4, "12 FreeRTOS", RBGFX_GRAY, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 192, 4, "3 TASKS + QUEUE", RBGFX_RGB(120, 130, 145), RBGFX_BLACK);
    rbgfx_hline(&disp.gfx, 10, 22, 300, RBGFX_RGB(34, 42, 56));

    uint16_t card_bg = RBGFX_RGB(16, 22, 32);
    rbgfx_fill_round_rect(&disp.gfx, 10, 26, 300, 34, 6, card_bg);
    rbgfx_fill_rect(&disp.gfx, 14, 26, 292, 3, RBGFX_CYAN);

    rb_label_t status;
    rb_chart_t chart;

    rb_label_init(&status);
    status.base.disp = &disp;
    status.base.visible = 1;
    status.base.background = card_bg;
    status.base.rect = (rb_rect_t){ 14, 33, 292, 22 };
    rb_label_set_align(&status, RB_LABEL_ALIGN_CENTER);
    (void)rb_label_apply_geometry(&status);
    rb_label_set_color(&status, RB_LABEL_CYAN, card_bg);

    rb_chart_init(&chart);
    chart.base.disp = &disp;
    chart.base.visible = 1;
    chart.base.rect = (rb_rect_t){ 10, 66, 300, 166 };
    rb_chart_set_mode(&chart, RB_CHART_MODE_HISTORY);
    rb_chart_set_history(&chart, g_hist, 180);
    rb_chart_set_channels(&chart, 1);
    rb_chart_set_channel_label(&chart, 0, "sig");
    rb_chart_set_range(&chart, 0.0f, 20.0f);
    (void)rb_chart_apply_geometry(&chart);

    rb_display_flush(&disp);

    sensor_sample_t msg = {0};
    while (1) {
        if (xQueueReceive(g_ui_q, &msg, pdMS_TO_TICKS(100)) == pdTRUE) {
            rb_chart_push_frame(&chart, &msg.metric, 1);
            if ((msg.seq % 5u) == 0u) {
                rb_label_printf(&status, "Seq:%lu Val:%.2f Drops:%lu %s",
                                (unsigned long)msg.seq, (double)msg.metric,
                                (unsigned long)msg.drops, msg.alert ? "ALERT" : "OK");
            }
            rb_display_flush(&disp);
        }
    }
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    g_ui_q = xQueueCreate(16, sizeof(sensor_sample_t));
    g_audio_q = xQueueCreate(4, sizeof(uint8_t));

    xTaskCreate(ui_task, "ui_owner", 6144, NULL, 4, NULL);
    xTaskCreate(audio_task, "audio_owner", 4096, NULL, 5, NULL);
    xTaskCreate(sensor_task, "sensor_acq", 4096, NULL, 6, NULL);
}
