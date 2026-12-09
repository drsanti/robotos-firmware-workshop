#ifndef ROBOTOS_AI_H
#define ROBOTOS_AI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "robotos_ai_model.h"
#include "robotos_imu_features.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct rb_ai rb_ai_t;
typedef struct rb_ai_sub rb_ai_sub_t;

typedef enum {
    RB_AI_CLOCK_UNSPECIFIED = 0,
    RB_AI_CLOCK_UNIX_EPOCH_NS = 1,
    RB_AI_CLOCK_MONOTONIC_NS = 2,
} rb_ai_clock_domain_t;

typedef enum {
    RB_AI_EVENT_RESULT = 0,
    RB_AI_EVENT_ENTER = 1,
    RB_AI_EVENT_EXIT = 2,
    RB_AI_EVENT_RECOGNITION = 3,
    RB_AI_EVENT_STATUS = 4,
} rb_ai_event_kind_t;

typedef struct {
    uint32_t struct_size;
    uint32_t generation;
    uint64_t sequence;
    uint64_t sample_timestamp_ns;
    rb_ai_clock_domain_t clock_domain;
    rb_ai_modality_t modality;
    rb_ai_event_kind_t kind;
    char model_id[RB_AI_ID_MAX_LEN];
    char model_version[RB_AI_VERSION_MAX_LEN];
    uint8_t model_digest[RB_AI_SHA256_BYTES];
    uint8_t tensor_index;
    uint8_t class_count;
    rb_ai_role_t role;
    rb_ai_policy_t policy;
    char class_id[RB_AI_ID_MAX_LEN];
    char class_name[RB_AI_NAME_MAX_LEN];
    char display_label[RB_AI_NAME_MAX_LEN];
    float score;
    float scores[RB_AI_MAX_CLASSES];
    uint32_t preprocess_us;
    uint32_t infer_us;
    uint32_t end_to_end_us;
    esp_err_t status;
} rb_ai_event_t;

typedef void (*rb_ai_event_cb_t)(const rb_ai_event_t *event, void *user);

typedef struct {
    uint32_t struct_size;
    rb_ai_modality_t modality;
    void *arena;               /* Caller-owned 16-byte aligned tensor arena (for TFLM) */
    size_t arena_bytes;
    size_t event_queue_depth;  /* Default 16 if 0 */
    uint32_t dispatch_task_stack; /* Default 4096 if 0 (ESP-IDF async mode) */
    uint32_t dispatch_task_prio;  /* Default 4 if 0 (ESP-IDF async mode) */
    bool async_dispatch;       /* true = background dispatch task on RTOS; false = rb_ai_dispatch_poll */
    bool diagnostics_enabled;
} rb_ai_config_t;

typedef struct {
    uint32_t struct_size;
    uint32_t generation;
    uint32_t inferences;
    uint32_t preprocess_us_last;
    uint32_t preprocess_us_max;
    uint32_t infer_us_last;
    uint32_t infer_us_max;
    uint32_t e2e_us_last;
    uint32_t e2e_us_max;
    uint32_t sample_drops;
    uint32_t event_drops;
    uint32_t queue_depth;
    uint32_t queue_high_water;
    uint32_t stale_rejects;
    size_t arena_used_bytes;
    size_t model_bytes;
    esp_err_t last_error;
} rb_ai_diagnostics_t;

/* Global ESP-NN / TFLM serialization lock across all instances. */
void rb_ai_ml_lock(void);
void rb_ai_ml_unlock(void);

/* Lifecycle */
esp_err_t rb_ai_create(const rb_ai_config_t *config, rb_ai_t **out);
void rb_ai_destroy(rb_ai_t *ai);

/* Validate and load an embedded model package. Preserves the previously active
 * model if validation fails. Increments generation and invalidates stale queued events. */
esp_err_t rb_ai_load_embedded(rb_ai_t *ai, const rb_ai_model_package_t *pkg);

esp_err_t rb_ai_start(rb_ai_t *ai);
esp_err_t rb_ai_stop(rb_ai_t *ai);
esp_err_t rb_ai_reset(rb_ai_t *ai);

/* Explicit application re-arm for ONE_SHOT gestures (e.g. validated external gate). */
esp_err_t rb_ai_rearm(rb_ai_t *ai);

/* Subscriptions: class-filtered subscriptions match stable class_id or exact name
 * within the currently loaded model generation (never by tensor index).
 * Returns ESP_ERR_NOT_FOUND if no model is loaded or the class does not exist. */
esp_err_t rb_ai_on_result(rb_ai_t *ai, rb_ai_event_cb_t cb, void *user, rb_ai_sub_t **out);
esp_err_t rb_ai_on_class(rb_ai_t *ai, const char *class_id_or_name,
                         rb_ai_event_cb_t cb, void *user, rb_ai_sub_t **out);
esp_err_t rb_ai_on_class_id(rb_ai_t *ai, const char *class_id,
                            rb_ai_event_cb_t cb, void *user, rb_ai_sub_t **out);
esp_err_t rb_ai_unsubscribe(rb_ai_sub_t *sub);

/* Inference / feeding (call from task context, never from ISR or capture callback). */
esp_err_t rb_ai_feed_imu(rb_ai_t *ai, const rb_imu_sample_t *samples, size_t count);

/* Feed precomputed score vector (e.g. from speech KWS utterance or host policy test). */
esp_err_t rb_ai_feed_scores(rb_ai_t *ai, uint64_t sample_timestamp_ns,
                            rb_ai_clock_domain_t clock_domain,
                            const float *scores, size_t count,
                            uint32_t preprocess_us, uint32_t infer_us,
                            bool utterance_complete);

/* Drain up to max_events queued events in the caller's task (0 = all available). */
size_t rb_ai_dispatch_poll(rb_ai_t *ai, size_t max_events);

esp_err_t rb_ai_get_diagnostics(const rb_ai_t *ai, rb_ai_diagnostics_t *out);
esp_err_t rb_ai_get_active_package(const rb_ai_t *ai, rb_ai_model_package_t *out);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_AI_H */
