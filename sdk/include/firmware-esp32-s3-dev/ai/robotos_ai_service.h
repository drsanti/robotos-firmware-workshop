#ifndef ROBOTOS_AI_SERVICE_H
#define ROBOTOS_AI_SERVICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "robotos_ai.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct rb_ai_service rb_ai_service_t;

typedef struct {
    uint32_t struct_size;             /* sizeof(rb_ai_service_config_t) */
    rb_ai_modality_t modality;        /* RB_AI_MODALITY_IMU or RB_AI_MODALITY_KWS */
    uint8_t *arena;                   /* Optional caller 16-byte aligned arena; NULL = SDK allocates */
    size_t arena_bytes;               /* 0 = default (64 KiB IMU / 0 KWS) */
    uint16_t sample_rate_hz;          /* 0 = default (50 Hz IMU / 16000 Hz KWS) */
    uint16_t hop_ms;                  /* 0 = use model hop_ms (default 200 ms) */
    uint8_t mic_gain_pct;             /* 0 = default 80 (KWS only) */
    uint8_t task_priority;            /* 0 = default 5 */
    uint32_t task_stack_bytes;        /* 0 = default 4096 */
    bool auto_fallback_embedded;      /* If true, load_partition falls back to fallback_pkg when empty */
    const rb_ai_model_package_t *fallback_pkg;
} rb_ai_service_config_t;

/* Decode a Studio/flash RIMU v1 binary package into rb_ai_model_package_t.
 * Validates header, feature profile, TFL3 magic, and both SHA-256 digests. */
esp_err_t rb_ai_decode_rimu_package(const uint8_t *buf, size_t len,
                                    size_t arena_bytes,
                                    rb_ai_model_package_t *out_pkg);

/* Create high-level AI service (checks board capabilities, allocates arena & runtime). */
esp_err_t rb_ai_service_create(const rb_ai_service_config_t *cfg, rb_ai_service_t **out);

/* Stop acquisition/inference and release all service resources cleanly. */
void rb_ai_service_destroy(rb_ai_service_t *svc);

/* Return underlying rb_ai_t* for rb_ai_on_class / rb_ai_on_result / rb_ai_rearm / diagnostics. */
rb_ai_t *rb_ai_service_get_ai(rb_ai_service_t *svc);

/* Load an embedded model package (transactional). */
esp_err_t rb_ai_service_load_embedded(rb_ai_service_t *svc, const rb_ai_model_package_t *pkg);

/* Load and validate persisted model from flash partition (default "tflm_models" if NULL),
 * with automatic rollback to the previous committed bank on corruption. */
esp_err_t rb_ai_service_load_partition(rb_ai_service_t *svc, const char *partition_label);

/* For KWS: synchronize rb_ai_t metadata with the currently active speech model. */
esp_err_t rb_ai_service_sync_speech_model(rb_ai_service_t *svc);

/* Start sensor acquisition, inference scheduling, and event dispatch. */
esp_err_t rb_ai_service_start(rb_ai_service_t *svc);

/* Stop sensor acquisition and inference cleanly. */
esp_err_t rb_ai_service_stop(rb_ai_service_t *svc);

/* Get latest microphone level (dBFS in [-96..0] and normalized peak [0..1]) for VU meters. */
esp_err_t rb_ai_service_get_audio_level(const rb_ai_service_t *svc,
                                        float *out_dbfs, float *out_peak);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_AI_SERVICE_H */
