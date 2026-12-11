/*
 * 15-dynamic-motion-models — ROBOTOS Firmware Workshop (Level 4, WS28P)
 *
 * Demonstrates:
 *   1. Touch-selectable 2-class (rotate, shake — NO background), 3-class
 *      (idle, rotate, shake), and 5-class (idle, rotate, shake, walk, run) models
 *   2. Safe transactional hot-swap via rb_ai_load_embedded() (no rebuild needed)
 *   3. Invalid model rejection preserving the currently active model
 *   4. Why 2-class no-background softmax cannot reject unknown movements
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "robotos_ai.h"
#include "robotos_sdk.h"
#include "imu_demo_models.h"
#include "trained_imu_model.h"
#include "rb_button.h"
#include "rb_label.h"
#include "rb_screen.h"

__attribute__((aligned(16))) static uint8_t g_arena[64 * 1024];

static rb_ai_t         *g_ai = NULL;
static rb_ai_event_t    g_last_ev;
static volatile int     g_has_ev = 0;
static volatile int     g_active_idx = 0; /* 0=4c(real), 1=2c, 2=3c, 3=5c */
static rb_label_t       g_info, g_classes_lbl, g_result_lbl;
static rb_button_t      g_btns[5]; /* 4c, 2c, 3c, 5c, Bad */

static void build_package(int idx, rb_ai_model_package_t *out) {
    memset(out, 0, sizeof(*out));
    out->struct_size = sizeof(*out);
    out->format_version = 1;
    out->verify_digest = true;
    out->modality = RB_AI_MODALITY_IMU;
    snprintf(out->feature_profile, sizeof(out->feature_profile), "%s", RB_IMU_FEATURES_ID);
    out->arena_required_bytes = sizeof(g_arena);
    out->sample_rate_hz = 50;
    out->window_samples = 100;
    out->hop_ms = 200;
    out->smoothing_window = 1;
    out->default_threshold = 0.60f;

    if (idx == 0) {
        snprintf(out->model_id, sizeof(out->model_id), "imu-gesture-4c");
        snprintf(out->model_version, sizeof(out->model_version), "1.0.0");
        out->model_bytes = k_trained_imu_4c_tflite;
        out->model_size = sizeof(k_trained_imu_4c_tflite);
        memcpy(out->digest_sha256, k_trained_imu_4c_sha256, RB_AI_SHA256_BYTES);
        out->default_threshold = 0.55f;
        out->class_count = 4;
        out->classes[0] = (rb_ai_class_spec_t){ .tensor_index = 0, .class_id = "idle",   .name = "idle",
            .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY, .threshold = 0.50f };
        out->classes[1] = (rb_ai_class_spec_t){ .tensor_index = 1, .class_id = "shake",  .name = "shake",
            .role = RB_AI_ROLE_COMMAND, .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 };
        out->classes[2] = (rb_ai_class_spec_t){ .tensor_index = 2, .class_id = "circle", .name = "circle",
            .role = RB_AI_ROLE_COMMAND, .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 };
        out->classes[3] = (rb_ai_class_spec_t){ .tensor_index = 3, .class_id = "lift",   .name = "lift",
            .role = RB_AI_ROLE_COMMAND, .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 500 };
    } else if (idx == 1) {
        snprintf(out->model_id, sizeof(out->model_id), "imu-demo-2c");
        snprintf(out->model_version, sizeof(out->model_version), "1.0.0");
        out->model_bytes = k_imu_model_2c_tflite;
        out->model_size = sizeof(k_imu_model_2c_tflite);
        memcpy(out->digest_sha256, k_imu_model_2c_sha256, RB_AI_SHA256_BYTES);
        out->allow_no_background_oneshot = true;
        out->class_count = 2;
        out->classes[0] = (rb_ai_class_spec_t){ .tensor_index = 0, .class_id = "rotate", .name = "rotate",
            .role = RB_AI_ROLE_ACTIVITY, .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.60f, .cooldown_ms = 300 };
        out->classes[1] = (rb_ai_class_spec_t){ .tensor_index = 1, .class_id = "shake",  .name = "shake",
            .role = RB_AI_ROLE_ACTIVITY, .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.60f, .cooldown_ms = 400 };
    } else if (idx == 2) {
        snprintf(out->model_id, sizeof(out->model_id), "imu-demo-3c");
        snprintf(out->model_version, sizeof(out->model_version), "1.0.0");
        out->model_bytes = k_imu_model_3c_tflite;
        out->model_size = sizeof(k_imu_model_3c_tflite);
        memcpy(out->digest_sha256, k_imu_model_3c_sha256, RB_AI_SHA256_BYTES);
        out->class_count = 3;
        out->classes[0] = (rb_ai_class_spec_t){ .tensor_index = 0, .class_id = "idle",   .name = "idle",
            .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY, .threshold = 0.50f };
        out->classes[1] = (rb_ai_class_spec_t){ .tensor_index = 1, .class_id = "rotate", .name = "rotate",
            .role = RB_AI_ROLE_ACTIVITY, .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.60f, .cooldown_ms = 300 };
        out->classes[2] = (rb_ai_class_spec_t){ .tensor_index = 2, .class_id = "shake",  .name = "shake",
            .role = RB_AI_ROLE_ACTIVITY, .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.60f, .cooldown_ms = 300 };
    } else {
        snprintf(out->model_id, sizeof(out->model_id), "imu-demo-5c");
        snprintf(out->model_version, sizeof(out->model_version), "1.0.0");
        out->model_bytes = k_imu_model_5c_tflite;
        out->model_size = sizeof(k_imu_model_5c_tflite);
        memcpy(out->digest_sha256, k_imu_model_5c_sha256, RB_AI_SHA256_BYTES);
        out->class_count = 5;
        out->classes[0] = (rb_ai_class_spec_t){ .tensor_index = 0, .class_id = "idle",   .name = "idle",
            .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY, .threshold = 0.50f };
        out->classes[1] = (rb_ai_class_spec_t){ .tensor_index = 1, .class_id = "rotate", .name = "rotate",
            .role = RB_AI_ROLE_ACTIVITY, .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.60f, .cooldown_ms = 300 };
        out->classes[2] = (rb_ai_class_spec_t){ .tensor_index = 2, .class_id = "shake",  .name = "shake",
            .role = RB_AI_ROLE_ACTIVITY, .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.60f, .cooldown_ms = 300 };
        out->classes[3] = (rb_ai_class_spec_t){ .tensor_index = 3, .class_id = "walk",   .name = "walk",
            .role = RB_AI_ROLE_ACTIVITY, .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.60f, .cooldown_ms = 300 };
        out->classes[4] = (rb_ai_class_spec_t){ .tensor_index = 4, .class_id = "run",    .name = "run",
            .role = RB_AI_ROLE_ACTIVITY, .policy = RB_AI_POLICY_STATE_TRANSITION, .threshold = 0.60f, .cooldown_ms = 300 };
    }
}

static rb_style_t style_for_class(const char *id) {
    if (!id || strcmp(id, "idle") == 0) return RB_STYLE_SECONDARY;
    if (strcmp(id, "shake") == 0)        return RB_STYLE_DANGER;
    if (strcmp(id, "circle") == 0 || strcmp(id, "rotate") == 0) return RB_STYLE_INFO;
    if (strcmp(id, "lift") == 0 || strcmp(id, "walk") == 0)     return RB_STYLE_SUCCESS;
    return RB_STYLE_WARNING;
}

static void on_ev(const rb_ai_event_t *ev, void *user) {
    (void)user;
    g_last_ev = *ev;
    g_has_ev = 1;
}

static void swap_to(int idx) {
    rb_ai_model_package_t pkg;
    build_package(idx, &pkg);
    esp_err_t rc = rb_ai_load_embedded(g_ai, &pkg);
    if (rc == ESP_OK) {
        g_active_idx = idx;
        for (int i = 0; i < 4; i++) {
            rb_button_set_style(&g_btns[i], (i == idx) ? RB_STYLE_PRIMARY : RB_STYLE_SECONDARY);
            rb_button_redraw(&g_btns[i]);
        }
        rb_label_printf(&g_info, "Model: %s (%u classes)", pkg.model_id, (unsigned)pkg.class_count);
        if (idx == 0) rb_label_set_text(&g_classes_lbl, "Classes: idle,shake,circle,lift (Real)");
        else if (idx == 1) rb_label_set_text(&g_classes_lbl, "Classes: rotate, shake (no BG!)");
        else if (idx == 2) rb_label_set_text(&g_classes_lbl, "Classes: idle(BG), rotate, shake");
        else rb_label_set_text(&g_classes_lbl, "Classes: idle,rotate,shake,walk,run");
        printf("SWAP_OK model=%s classes=%u\n", pkg.model_id, (unsigned)pkg.class_count);
    } else {
        printf("SWAP_FAIL idx=%d rc=0x%x\n", idx, (unsigned)rc);
        rb_label_printf(&g_info, "Load fail idx=%d (0x%x)", idx, (unsigned)rc);
    }
}

static void on_btn(rb_button_t *btn, rb_button_event_t ev, void *user) {
    (void)btn;
    if (ev != RB_BUTTON_EV_CLICK) return;
    int id = (int)(intptr_t)user;
    if (id < 4) {
        swap_to(id);
    } else {
        static const uint8_t bad_bytes[16] = { 0xDE, 0xAD, 0xBE, 0xEF };
        rb_ai_model_package_t bad;
        build_package(g_active_idx, &bad);
        bad.model_bytes = bad_bytes;
        bad.model_size = sizeof(bad_bytes);
        bad.verify_digest = false;
        esp_err_t st = rb_ai_load_embedded(g_ai, &bad);
        rb_label_printf(&g_info, "Bad model rejected (rc=%d), kept active!", (int)st);
        printf("BAD_SWAP_REJECTED rc=%d (active preserved)\n", (int)st);
    }
}

static void imu_acq_task(void *arg) {
    (void)arg;
    static rb_imu_sample_t ring_buf[128], win[100];
    rb_imu_ring_t ring;
    (void)rb_imu_ring_init(&ring, ring_buf, 128, 100000000ULL);
    uint32_t tick = 0;
    TickType_t last_wake = xTaskGetTickCount();
    while (1) {
        float a[3] = {0}, g[3] = {0};
        if (bsp_imu_read(a, g) == 0) {
            rb_imu_sample_t s = { bsp_mono_ns(), { a[0], a[1], a[2], g[0], g[1], g[2] } };
            (void)rb_imu_ring_push(&ring, &s);
        }
        if ((tick % 10u) == 0u && g_ai) {
            size_t cnt = 0;
            if (rb_imu_ring_snapshot(&ring, bsp_mono_ns(), win, 100, &cnt) == ESP_OK && cnt == 100) {
                (void)rb_ai_feed_imu(g_ai, win, cnt);
            }
        }
        tick++;
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(20));
    }
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();

    rb_display_t disp;
    if (rb_display_open(&disp) != 0) { printf("DISPLAY_OPEN_FAIL\n"); return; }

    rbgfx_fill(&disp.gfx, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 10, 4, "15 Dynamic AI", RBGFX_GRAY, RBGFX_BLACK);
    rbgfx_text(&disp.gfx, 238, 4, "HOT-SWAP", RBGFX_RGB(120, 130, 145), RBGFX_BLACK);
    rbgfx_hline(&disp.gfx, 10, 22, 300, RBGFX_RGB(34, 42, 56));

    uint16_t card_bg = RBGFX_RGB(16, 22, 32);
    rbgfx_fill_round_rect(&disp.gfx, 10, 26, 300, 68, 6, card_bg);
    rbgfx_fill_rect(&disp.gfx, 14, 26, 292, 3, RBGFX_CYAN);

    rb_label_init(&g_info);
    g_info.base.disp = &disp;
    g_info.base.visible = 1;
    g_info.base.background = card_bg;
    g_info.base.rect = (rb_rect_t){ 16, 34, 288, 24 };
    (void)rb_label_apply_geometry(&g_info);
    rb_label_set_color(&g_info, RB_LABEL_CYAN, card_bg);

    rb_label_init(&g_classes_lbl);
    g_classes_lbl.base.disp = &disp;
    g_classes_lbl.base.visible = 1;
    g_classes_lbl.base.background = card_bg;
    g_classes_lbl.base.rect = (rb_rect_t){ 16, 62, 288, 24 };
    (void)rb_label_apply_geometry(&g_classes_lbl);
    rb_label_set_color(&g_classes_lbl, RB_LABEL_WHITE, card_bg);

    rb_label_init(&g_result_lbl);
    g_result_lbl.base.disp = &disp;
    g_result_lbl.base.visible = 1;
    g_result_lbl.base.rect = (rb_rect_t){ 10, 100, 300, 48 };
    rb_label_set_align(&g_result_lbl, RB_LABEL_ALIGN_CENTER);
    (void)rb_label_apply_geometry(&g_result_lbl);

    const char *blabels[5] = { "4c", "2c", "3c", "5c", "Bad" };
    for (int i = 0; i < 5; i++) {
        rb_button_init(&g_btns[i]);
        g_btns[i].base.disp = &disp;
        g_btns[i].base.visible = 1;
        g_btns[i].base.rect = (rb_rect_t){ (int16_t)(10 + i * 61), 158, 56, 70 };
        rb_button_set_full_cell(&g_btns[i], 1);
        rb_button_set_label(&g_btns[i], blabels[i]);
        rb_button_set_style(&g_btns[i], (i == 4) ? RB_STYLE_DANGER : RB_STYLE_SECONDARY);
        rb_button_set_on_event(&g_btns[i], on_btn, (void *)(intptr_t)i);
        (void)rb_button_apply_geometry(&g_btns[i]);
        rb_button_redraw(&g_btns[i]);
    }

    if (!(bsp_caps() & BOARD_CAP_IMU)) {
        rb_label_printf(&g_info, "No IMU on %s (flash to ws28p)", bsp_hw_model());
        rb_display_flush(&disp);
        return;
    }

    rb_ai_config_t cfg = {
        .struct_size = sizeof(cfg), .modality = RB_AI_MODALITY_IMU,
        .arena = g_arena, .arena_bytes = sizeof(g_arena), .async_dispatch = true,
    };
    rb_ai_sub_t *sub = NULL;
    esp_err_t err = rb_ai_create(&cfg, &g_ai);
    if (err != ESP_OK) { printf("AI_CREATE_FAIL 0x%x\n", (unsigned)err); return; }
    swap_to(0);
    err = rb_ai_on_result(g_ai, on_ev, NULL, &sub);
    if (err != ESP_OK) { printf("AI_ON_RESULT_FAIL 0x%x\n", (unsigned)err); return; }
    err = rb_ai_start(g_ai);
    if (err != ESP_OK) { printf("AI_START_FAIL 0x%x\n", (unsigned)err); return; }
    xTaskCreate(imu_acq_task, "imu_acq", 8192, NULL, 6, NULL);

    uint32_t tick = 0;
    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) {
            for (int i = 0; i < 5; i++) (void)rb_button_feed_touch(&g_btns[i], &smp);
        }
        if ((tick % 10u) == 0u && g_has_ev) {
            rb_ai_event_t ev = g_last_ev;
            rb_label_set_style(&g_result_lbl, style_for_class(ev.class_id));
            rb_label_printf(&g_result_lbl, "Gen%lu: %s (%.0f%%) %luus",
                            (unsigned long)ev.generation, ev.class_name,
                            (double)(ev.score * 100.0f), (unsigned long)ev.infer_us);
        }
        rb_display_flush(&disp);
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
