#ifndef ROBOTOS_AI_ACTIONS_H
#define ROBOTOS_AI_ACTIONS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "robotos_ai.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RB_AI_MAX_ACTION_BINDINGS 16u

typedef enum {
    RB_AI_ACTION_NONE = 0,
    RB_AI_ACTION_DISPLAY_TEXT = 1,
    RB_AI_ACTION_PLAY_TONE = 2,
    RB_AI_ACTION_SET_RGB = 3,
    RB_AI_ACTION_CALLBACK = 4,
} rb_ai_action_kind_t;

typedef struct rb_ai_action_binding rb_ai_action_binding_t;
typedef void (*rb_ai_action_fn_t)(const rb_ai_event_t *ev,
                                  const rb_ai_action_binding_t *binding,
                                  void *user);

struct rb_ai_action_binding {
    char class_id_or_name[RB_AI_NAME_MAX_LEN];
    rb_ai_action_kind_t kind;
    rb_ai_event_kind_t trigger_kind; /* e.g. RB_AI_EVENT_RECOGNITION or RB_AI_EVENT_ENTER */
    char text[64];
    uint16_t tone_hz;
    uint16_t tone_ms;
    uint8_t rgb[3];
    rb_ai_action_fn_t fn;
    void *user;
    /* Populated by router validation against active model catalog: */
    bool active;
    esp_err_t bind_status;
};

typedef struct rb_ai_action_router rb_ai_action_router_t;

/* Create a dynamic action router attached to an rb_ai_t runtime. */
esp_err_t rb_ai_action_router_create(rb_ai_t *ai, rb_ai_action_router_t **out);

/* Unsubscribe and free the router. */
void rb_ai_action_router_destroy(rb_ai_action_router_t *r);

/* Set declarative class-to-action bindings and validate against the active model.
 * Missing classes are marked active=false, bind_status=ESP_ERR_NOT_FOUND (never remapped). */
esp_err_t rb_ai_action_router_set_bindings(rb_ai_action_router_t *r,
                                           const rb_ai_action_binding_t *bindings,
                                           size_t count,
                                           size_t *out_active_count);

/* Re-validate bindings against the currently active model (also runs automatically on gen change). */
esp_err_t rb_ai_action_router_revalidate(rb_ai_action_router_t *r, size_t *out_active_count);

/* Copy current bindings (with active/bind_status) for diagnostics/UI. */
size_t rb_ai_action_router_get_bindings(const rb_ai_action_router_t *r,
                                        rb_ai_action_binding_t *out,
                                        size_t max_out);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_AI_ACTIONS_H */
