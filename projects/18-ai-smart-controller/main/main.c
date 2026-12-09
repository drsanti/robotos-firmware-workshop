/*
 * 18-ai-smart-controller — ROBOTOS Firmware Workshop (Level 4, Both)
 *
 * Demonstrates:
 *   1. Board-capability-aware rb_ai_service_t (WS28P -> IMU, ES3C28P -> Speech)
 *   2. Declarative class-to-action mapping via rb_ai_action_router_t
 *   3. Explicit Arm / Disarm state machine controlled via touch UI
 *   4. Harmless demo actuator output (LCD state + RGB LED where supported)
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "bsp.h"
#include "robotos_ai.h"
#include "robotos_ai_actions.h"
#include "robotos_ai_service.h"
#include "robotos_sdk.h"
#include "trained_imu_model.h"
#include "ui/display.h"
#include "ui/gfx.h"

static rb_ai_service_t       *g_svc = NULL;
static rb_ai_action_router_t *g_router = NULL;
static rb_ai_model_package_t  g_imu_pkg;
static volatile int           g_armed = 1;
static volatile uint32_t      g_triggers = 0;
static char                   g_last_act[48] = "idle";
static volatile uint16_t      g_act_bg = 0x3186; /* dark slate */

static uint16_t color_for_action(const char *id) {
    if (!id || strcmp(id, "idle") == 0 || strcmp(id, "off") == 0) return RBGFX_RGB(44, 50, 62);
    if (strstr(id, "shake") || strstr(id, "red") || strstr(id, "stop"))   return RBGFX_RGB(190, 44, 44);
    if (strstr(id, "circle") || strstr(id, "blue") || strstr(id, "next")) return RBGFX_RGB(38, 112, 210);
    if (strstr(id, "lift") || strstr(id, "green") || strstr(id, "start")) return RBGFX_RGB(34, 148, 70);
    return RBGFX_RGB(190, 128, 24);
}

static void on_ctrl_action(const rb_ai_event_t *ev, const rb_ai_action_binding_t *binding, void *user) {
    (void)user;
    if (!g_armed) return;
    if (ev->kind == RB_AI_EVENT_RESULT && ev->score < 0.45f) return;
    g_triggers++;
    g_act_bg = color_for_action(ev->class_id);
    if (binding && (binding->rgb[0] || binding->rgb[1] || binding->rgb[2]) && (bsp_caps() & BOARD_CAP_LED)) {
        bsp_led_rgb(binding->rgb[0], binding->rgb[1], binding->rgb[2]);
    }
    snprintf(g_last_act, sizeof(g_last_act), "%.10s (%d%%)",
             ev->class_name, (int)(ev->score * 100.0f));
    printf("SMART_CTRL trigger=%s score=%.3f total=%lu\n",
           ev->class_name, (double)ev->score, (unsigned long)g_triggers);
}

static void toggle_arm(void) {
    g_armed = !g_armed;
    if (g_svc) {
        if (g_armed) (void)rb_ai_service_start(g_svc);
        else (void)rb_ai_service_stop(g_svc);
    }
    if (!g_armed && (bsp_caps() & BOARD_CAP_LED)) bsp_led_rgb(24, 0, 0);
    else if (g_armed && (bsp_caps() & BOARD_CAP_LED)) bsp_led_rgb(0, 0, 0);
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();
    const uint32_t caps = bsp_caps();
    const int use_imu = (caps & BOARD_CAP_IMU) != 0;
    const int use_mic = (!use_imu) && ((caps & BOARD_CAP_MIC) != 0);

    display_dev_t *disp = bsp_display();
    uint16_t *fb = disp ? (uint16_t *)bsp_fb_alloc((size_t)disp->res.width * disp->res.height * 2u) : NULL;
    rbgfx_t gfx;
    int has_gfx = (disp && fb && rbgfx_init(&gfx, fb, disp->res.width, disp->res.height, disp) == 0);

    if (use_imu) {
        g_imu_pkg = (rb_ai_model_package_t){
            .struct_size = sizeof(g_imu_pkg), .format_version = 1,
            .model_id = "ctrl-imu-4c", .model_version = "1.0.0",
            .verify_digest = true, .modality = RB_AI_MODALITY_IMU,
            .feature_profile = RB_IMU_FEATURES_ID,
            .model_bytes = k_trained_imu_4c_tflite, .model_size = sizeof(k_trained_imu_4c_tflite),
            .arena_required_bytes = 64u * 1024u,
            .sample_rate_hz = 50, .window_samples = 100, .hop_ms = 200,
            .smoothing_window = 1, .default_threshold = 0.55f, .class_count = 4,
            .classes = {
                { .tensor_index = 0, .class_id = "idle",   .name = "idle",   .role = RB_AI_ROLE_BACKGROUND, .policy = RB_AI_POLICY_RESULT_ONLY },
                { .tensor_index = 1, .class_id = "shake",  .name = "shake",  .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 400 },
                { .tensor_index = 2, .class_id = "circle", .name = "circle", .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 400 },
                { .tensor_index = 3, .class_id = "lift",   .name = "lift",   .role = RB_AI_ROLE_COMMAND,    .policy = RB_AI_POLICY_ONE_SHOT, .threshold = 0.55f, .cooldown_ms = 400 },
            },
        };
        memcpy(g_imu_pkg.digest_sha256, k_trained_imu_4c_sha256, RB_AI_SHA256_BYTES);

        rb_ai_service_config_t cfg = {
            .struct_size = sizeof(cfg), .modality = RB_AI_MODALITY_IMU, .arena_bytes = 64u * 1024u,
            .auto_fallback_embedded = true, .fallback_pkg = &g_imu_pkg,
        };
        if (rb_ai_service_create(&cfg, &g_svc) != ESP_OK ||
            rb_ai_service_load_partition(g_svc, "tflm_models") != ESP_OK ||
            rb_ai_action_router_create(rb_ai_service_get_ai(g_svc), &g_router) != ESP_OK) return;

        rb_ai_action_binding_t bindings[] = {
            { .class_id_or_name = "shake",  .kind = RB_AI_ACTION_CALLBACK, .trigger_kind = RB_AI_EVENT_RECOGNITION, .fn = on_ctrl_action },
            { .class_id_or_name = "circle", .kind = RB_AI_ACTION_CALLBACK, .trigger_kind = RB_AI_EVENT_RECOGNITION, .fn = on_ctrl_action },
            { .class_id_or_name = "lift",   .kind = RB_AI_ACTION_CALLBACK, .trigger_kind = RB_AI_EVENT_RECOGNITION, .fn = on_ctrl_action },
            { .class_id_or_name = "rotate", .kind = RB_AI_ACTION_CALLBACK, .trigger_kind = RB_AI_EVENT_RECOGNITION, .fn = on_ctrl_action },
        };
        (void)rb_ai_action_router_set_bindings(g_router, bindings, 4, NULL);
        if (rb_ai_service_start(g_svc) != ESP_OK) return;
    } else if (use_mic) {
        rb_ai_service_config_t cfg = { .struct_size = sizeof(cfg), .modality = RB_AI_MODALITY_KWS, .mic_gain_pct = 75 };
        if (rb_ai_service_create(&cfg, &g_svc) != ESP_OK ||
            rb_ai_action_router_create(rb_ai_service_get_ai(g_svc), &g_router) != ESP_OK) return;

        rb_ai_model_package_t kws_pkg = {0};
        (void)rb_ai_get_active_package(rb_ai_service_get_ai(g_svc), &kws_pkg);
        rb_ai_action_binding_t bindings[RB_AI_MAX_ACTION_BINDINGS] = {0};
        size_t nb = 0;
        static const uint8_t k_rgb[4][3] = { {128, 0, 0}, {0, 128, 0}, {0, 0, 128}, {128, 96, 0} };
        for (uint8_t i = 0; i < kws_pkg.class_count && nb < RB_AI_MAX_ACTION_BINDINGS; i++) {
            const rb_ai_class_spec_t *cs = &kws_pkg.classes[i];
            printf("KWS_CLASS[%u] id='%s' name='%s' role=%d\n",
                   (unsigned)i, cs->class_id, cs->name, (int)cs->role);
            if (cs->role != RB_AI_ROLE_COMMAND) continue;
            rb_ai_action_binding_t *b = &bindings[nb++];
            snprintf(b->class_id_or_name, sizeof(b->class_id_or_name), "%s", cs->class_id);
            b->kind = RB_AI_ACTION_CALLBACK;
            b->trigger_kind = RB_AI_EVENT_RESULT;
            b->fn = on_ctrl_action;
            if (strstr(cs->class_id, "red") || strstr(cs->class_id, "stop") || strstr(cs->name, "แดง")) {
                b->rgb[0] = 128;
            } else if (strstr(cs->class_id, "green") || strstr(cs->class_id, "start") || strstr(cs->name, "เขียว")) {
                b->rgb[1] = 128;
            } else if (strstr(cs->class_id, "blue") || strstr(cs->class_id, "next") || strstr(cs->name, "ฟ้า") || strstr(cs->name, "น้ำเงิน")) {
                b->rgb[2] = 128;
            } else if (strstr(cs->class_id, "off") == NULL) {
                memcpy(b->rgb, k_rgb[i & 3u], 3);
            }
        }
        size_t active_cnt = 0;
        (void)rb_ai_action_router_set_bindings(g_router, bindings, nb, &active_cnt);
        printf("SMART_CTRL KWS model=%s bindings=%u active=%u\n",
               kws_pkg.model_id, (unsigned)nb, (unsigned)active_cnt);
        if (rb_ai_service_start(g_svc) != ESP_OK) return;
    }

    uint32_t tick = 0;
    int touch_prev = 0;
    while (1) {
        bsp_touch_sample_t smp = {0};
        int touch_now = (bsp_touch_read(&smp) == 0 && smp.n > 0 && smp.pts[0].event != 1);
        if (touch_now && !touch_prev && smp.pts[0].y >= 178) {
            toggle_arm();
        }
        touch_prev = touch_now;

        if (has_gfx && (tick % 8u) == 0u) {
            uint16_t badge_bg = g_armed ? RBGFX_RGB(28, 138, 68) : RBGFX_RGB(184, 44, 44);
            uint16_t card_bg = g_armed ? g_act_bg : RBGFX_RGB(56, 32, 36);
            rbgfx_fill(&gfx, RBGFX_BLACK);
            rbgfx_fill_round_rect(&gfx, 8, 8, disp->res.width - 16, 34, 6, RBGFX_RGB(28, 56, 94));
            rbgfx_text_scaled(&gfx, 14, 15, "18 Controller", RBGFX_WHITE, RBGFX_RGB(28, 56, 94), 2);
            rbgfx_fill_round_rect(&gfx, disp->res.width - 86, 13, 72, 24, 5, badge_bg);
            rbgfx_text(&gfx, disp->res.width - 78, 21, g_armed ? "ARMED" : "DISARM", RBGFX_WHITE, badge_bg);

            rbgfx_text_fmt(&gfx, 12, 48, RBGFX_CYAN, RBGFX_BLACK,
                           "Board: %s (%s)  |  Triggers: %lu",
                           bsp_hw_model(), use_imu ? "IMU" : (use_mic ? "MIC" : "NONE"),
                           (unsigned long)g_triggers);

            rbgfx_fill_round_rect(&gfx, 10, 68, disp->res.width - 20, 104, 8, card_bg);
            rbgfx_text_scaled(&gfx, 24, 90, g_armed ? g_last_act : "DISARMED", RBGFX_WHITE, card_bg, 2);
            rbgfx_text(&gfx, 24, 128,
                       use_mic ? "Speak: red / green / blue" : "Gesture: shake / circle / lift",
                       RBGFX_WHITE, card_bg);
            rbgfx_text(&gfx, 24, 148, "Action Router -> RGB LED & LCD", RBGFX_GRAY, card_bg);

            uint16_t btn_bg = g_armed ? RBGFX_RGB(184, 44, 44) : RBGFX_RGB(28, 138, 68);
            rbgfx_fill_round_rect(&gfx, 16, 184, disp->res.width - 32, 44, 8, btn_bg);
            rbgfx_text_scaled(&gfx, g_armed ? 72 : 48, 196,
                              g_armed ? "DISARM AI" : "ARM AI", RBGFX_WHITE, btn_bg, 2);

            bsp_display_lock(); rbgfx_flush(&gfx); bsp_display_unlock();
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
