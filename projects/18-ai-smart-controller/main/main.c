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
#include "rb_button.h"
#include "rb_label.h"
#include "rb_screen.h"

static rb_ai_service_t       *g_svc = NULL;
static rb_ai_action_router_t *g_router = NULL;
static rb_ai_model_package_t  g_imu_pkg;
static volatile int           g_armed = 1;
static volatile uint32_t      g_triggers = 0;
static char                   g_last_act[48] = "idle";
static volatile rb_style_t    g_act_style = RB_STYLE_SECONDARY;
static rb_label_t             g_state_lbl, g_act_lbl;
static rb_button_t            g_arm_btn;

static rb_style_t style_for_action(const char *id) {
    if (!id || strcmp(id, "idle") == 0 || strcmp(id, "off") == 0) return RB_STYLE_SECONDARY;
    if (strcmp(id, "shake") == 0 || strcmp(id, "red") == 0 || strcmp(id, "stop") == 0) return RB_STYLE_DANGER;
    if (strcmp(id, "circle") == 0 || strcmp(id, "blue") == 0 || strcmp(id, "next") == 0) return RB_STYLE_INFO;
    if (strcmp(id, "lift") == 0 || strcmp(id, "green") == 0 || strcmp(id, "start") == 0) return RB_STYLE_SUCCESS;
    return RB_STYLE_WARNING;
}

static void on_ctrl_action(const rb_ai_event_t *ev, const rb_ai_action_binding_t *binding, void *user) {
    (void)user;
    if (!g_armed) return;
    if (ev->kind == RB_AI_EVENT_RESULT && ev->score < 0.45f) return;
    g_triggers++;
    g_act_style = style_for_action(ev->class_id);
    if (binding && (binding->rgb[0] || binding->rgb[1] || binding->rgb[2]) && (bsp_caps() & BOARD_CAP_LED)) {
        bsp_led_rgb(binding->rgb[0], binding->rgb[1], binding->rgb[2]);
    }
    snprintf(g_last_act, sizeof(g_last_act), "%.16s (%d%%)",
             ev->class_name, (int)(ev->score * 100.0f));
    printf("SMART_CTRL trigger=%s score=%.3f total=%lu\n",
           ev->class_name, (double)ev->score, (unsigned long)g_triggers);
}

static void on_arm_click(rb_button_t *btn, rb_button_event_t ev, void *user) {
    (void)btn; (void)user;
    if (ev != RB_BUTTON_EV_CLICK) return;
    g_armed = !g_armed;
    if (g_svc) {
        if (g_armed) (void)rb_ai_service_start(g_svc);
        else (void)rb_ai_service_stop(g_svc);
    }
    if (!g_armed && (bsp_caps() & BOARD_CAP_LED)) bsp_led_rgb(24, 0, 0);
    rb_button_set_label(&g_arm_btn, g_armed ? "DISARM CONTROLLER" : "ARM CONTROLLER");
    rb_button_set_style(&g_arm_btn, g_armed ? RB_STYLE_DANGER : RB_STYLE_SUCCESS);
    rb_button_redraw(&g_arm_btn);
}

void app_main(void) {
    (void)nvs_flash_init();
    bsp_init();
    const uint32_t caps = bsp_caps();
    const int use_imu = (caps & BOARD_CAP_IMU) != 0;
    const int use_mic = (!use_imu) && ((caps & BOARD_CAP_MIC) != 0);

    rb_display_t disp = {0};
    if (rb_display_open(&disp) != 0) return;

    rb_screen_t scr;
    rb_layout_t root;
    rb_label_t  title;
    rb_screen_init(&scr, &disp);
    rb_layout_init(&root, &scr, RB_LAYOUT_ROWS, 4, 1, 8);
    rb_screen_set_root(&scr, &root.base);

    rb_label_init(&title);
    rb_label_set_scale(&title, 2);
    rb_label_set_style(&title, RB_STYLE_PRIMARY);
    rb_label_set_text(&title, "18 Smart Controller");
    rb_layout_add(&root, &title.base);

    rb_label_init(&g_state_lbl);
    rb_label_set_align(&g_state_lbl, RB_LABEL_ALIGN_CENTER);
    rb_label_set_style(&g_state_lbl, RB_STYLE_SUCCESS);
    rb_layout_add(&root, &g_state_lbl.base);

    rb_label_init(&g_act_lbl);
    rb_label_set_scale(&g_act_lbl, 2);
    rb_label_set_align(&g_act_lbl, RB_LABEL_ALIGN_CENTER);
    rb_label_set_style(&g_act_lbl, RB_STYLE_SECONDARY);
    rb_layout_add(&root, &g_act_lbl.base);

    rb_button_init(&g_arm_btn);
    rb_button_set_label(&g_arm_btn, "DISARM CONTROLLER");
    rb_button_set_style(&g_arm_btn, RB_STYLE_DANGER);
    rb_button_set_on_event(&g_arm_btn, on_arm_click, NULL);
    rb_layout_add(&root, &g_arm_btn.base);
    rb_screen_reflow(&scr);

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
    while (1) {
        bsp_touch_sample_t smp = {0};
        if (bsp_touch_read(&smp) == 0) (void)rb_button_feed_touch(&g_arm_btn, &smp);
        if ((tick % 10u) == 0u) {
            rb_label_set_style(&g_state_lbl, g_armed ? RB_STYLE_SUCCESS : RB_STYLE_DANGER);
            rb_label_printf(&g_state_lbl, "%s (%s)  Triggers:%lu",
                            bsp_hw_model(), g_armed ? "ARMED" : "DISARMED", (unsigned long)g_triggers);
            rb_label_set_style(&g_act_lbl, g_act_style);
            rb_label_printf(&g_act_lbl, "%s", g_last_act);
            rb_display_flush(&disp);
        }
        tick++;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
