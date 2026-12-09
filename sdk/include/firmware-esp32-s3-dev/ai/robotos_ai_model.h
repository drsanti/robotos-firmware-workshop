#ifndef ROBOTOS_AI_MODEL_H
#define ROBOTOS_AI_MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RB_AI_MAX_CLASSES        16u
#define RB_AI_PACKAGE_VERSION    1u
#define RB_AI_ID_MAX_LEN         32u
#define RB_AI_NAME_MAX_LEN       32u
#define RB_AI_PROFILE_MAX_LEN    32u
#define RB_AI_VERSION_MAX_LEN    16u
#define RB_AI_SHA256_BYTES       32u

typedef enum {
    RB_AI_MODALITY_IMU = 1,
    RB_AI_MODALITY_KWS = 2,
    RB_AI_MODALITY_CUSTOM = 3,
} rb_ai_modality_t;

typedef enum {
    RB_AI_ROLE_BACKGROUND = 0,
    RB_AI_ROLE_COMMAND = 1,
    RB_AI_ROLE_ACTIVITY = 2,
    RB_AI_ROLE_CLASSIFICATION = 3,
} rb_ai_role_t;

typedef enum {
    RB_AI_POLICY_RESULT_ONLY = 0,
    RB_AI_POLICY_STATE_TRANSITION = 1,
    RB_AI_POLICY_ONE_SHOT = 2,
    RB_AI_POLICY_COOLDOWN_REPEAT = 3,
    RB_AI_POLICY_SPEECH_UTTERANCE = 4,
} rb_ai_policy_t;

typedef struct {
    uint8_t tensor_index;
    char class_id[RB_AI_ID_MAX_LEN];
    char name[RB_AI_NAME_MAX_LEN];
    char display_label[RB_AI_NAME_MAX_LEN];
    rb_ai_role_t role;
    rb_ai_policy_t policy;
    float threshold;         /* [0, 1]; 0 uses package default_threshold */
    uint32_t cooldown_ms;    /* Minimum ms between hits for ONE_SHOT / COOLDOWN_REPEAT */
    uint8_t debounce_count;  /* Consecutive windows for STATE_TRANSITION (0 -> 1) */
    uint32_t rearm_mask;     /* Bitmask of tensor indices that re-arm this ONE_SHOT class; 0 = any background */
    uint8_t color_rgb[3];
    bool color_valid;
} rb_ai_class_spec_t;

typedef struct {
    uint32_t struct_size;
    uint32_t format_version;
    char model_id[RB_AI_ID_MAX_LEN];
    char model_version[RB_AI_VERSION_MAX_LEN];
    uint8_t digest_sha256[RB_AI_SHA256_BYTES];
    bool verify_digest;      /* If true, model_bytes SHA-256 must match digest_sha256 */
    rb_ai_modality_t modality;
    char feature_profile[RB_AI_PROFILE_MAX_LEN]; /* e.g. "imu_si_50hz_100x6_v1", "kws_fft_mel_v1" */
    const uint8_t *model_bytes;
    size_t model_size;
    size_t arena_required_bytes;
    uint16_t sample_rate_hz;
    uint16_t window_samples;
    uint16_t hop_ms;
    uint8_t smoothing_window; /* 1..3 */
    float default_threshold;  /* [0, 1] */
    bool allow_no_background_oneshot; /* Explicit opt-in for validated external release/gate */
    bool allow_cooldown_repeat;       /* Explicit opt-in for COOLDOWN_REPEAT policy */
    uint8_t class_count;              /* 2..RB_AI_MAX_CLASSES */
    rb_ai_class_spec_t classes[RB_AI_MAX_CLASSES];
} rb_ai_model_package_t;

/* Compute SHA-256 over arbitrary bytes. */
void rb_ai_sha256(const void *data, size_t len, uint8_t out_digest[RB_AI_SHA256_BYTES]);

/* Compute SHA-256 over data[0..len), skipping byte range [skip_off, skip_off+skip_len). */
void rb_ai_sha256_skip(const void *data, size_t len, size_t skip_off, size_t skip_len,
                       uint8_t out_digest[RB_AI_SHA256_BYTES]);

/* Validate package metadata, SHA-256 digest, TFLite flatbuffer magic,
 * class IDs/names/indices, roles, and policies before model activation. */
esp_err_t rb_ai_validate_package(const rb_ai_model_package_t *pkg,
                                 char *err_buf, size_t err_cap);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_AI_MODEL_H */
