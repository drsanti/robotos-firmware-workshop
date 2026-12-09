/*
 * Packed MlStatus / HELLO reply (little-endian).
 * Magic 'MLST'. Schema 4 adds model_id (S6).
 */
#ifndef ROBOTOS_ML_STATUS_H
#define ROBOTOS_ML_STATUS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_STATUS_MAGIC       0x54534C4Du /* 'MLST' LE */
#define ML_STATUS_SCHEMA      4u
#define ML_FW_VERSION_MAX     24u
#define ML_HW_MODEL_MAX       16u
#define ML_AFE_ID_MAX         16u
#define ML_MODEL_ID_MAX_ST    16u

#define ML_CMD_HELLO          0x01u
/* Read-only paged diagnostics v1, pages 0..3 (48-byte ACK details). */
#define ML_CMD_DIAGNOSTICS    0x09u

typedef struct ml_status {
    uint16_t schema_version;
    uint16_t flags;
    uint32_t caps;
    uint32_t proto_version;
    char fw_version[ML_FW_VERSION_MAX];
    char hw_model[ML_HW_MODEL_MAX];
    uint16_t profile_count;
    uint16_t node_type_count;
    uint16_t active_profile;
    /** S23: fitted centroid class count (0 if none). Was reserved1. */
    uint16_t centroid_n;
    uint32_t config_hash;
    char afe_id[ML_AFE_ID_MAX];
    char model_id[ML_MODEL_ID_MAX_ST]; /* S6 — empty until bind */
} ml_status_t;

void ml_status_fill(ml_status_t *out, uint32_t caps, const char *fw_version,
                    const char *hw_model, uint16_t active_profile,
                    uint32_t config_hash, const char *afe_id,
                    const char *model_id);

size_t ml_status_encode(const ml_status_t *st, uint8_t *buf, size_t cap);

int ml_status_decode(const uint8_t *buf, size_t len, ml_status_t *out);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_STATUS_H */
