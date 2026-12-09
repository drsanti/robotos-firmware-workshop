/*
 * S6 embedded model slots + bind cmd (MlCmd 0x05).
 * v1: select by model_id + CRC; weights stay in image.
 */
#ifndef ROBOTOS_ML_MODEL_H
#define ROBOTOS_ML_MODEL_H

#include <stddef.h>
#include <stdint.h>
#include "ml_tflite_v2.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ML_CMD_MODEL          0x05u
#define ML_MODEL_BIND         1u
#define ML_MODEL_CENTROIDS    2u /* n_classes + feat_dim + u32 bins */
#define ML_MODEL_BFM1_BEGIN   3u /* u32 total_len LE */
#define ML_MODEL_BFM1_DATA    4u /* u32 offset LE + bytes */
#define ML_MODEL_BFM1_COMMIT  5u /* validate + activate */
#define ML_MODEL_ID_MAX       16u
#define ML_MODEL_SLOT_COUNT   5u

#define ML_MODEL_STUB_KWS_V1  "stub_kws_v1"
#define ML_MODEL_STUB_VAD_V1  "stub_vad_v1"
#define ML_MODEL_FIT_KWS_V1   "fit_kws_v1"
#define ML_MODEL_TFLITE_KWS_V1 "tflite_kws_v1"

/* Canonical CRC for a model_id (host must match). */
uint32_t ml_model_crc_for_id(const char *model_id);

/* 0 ok, -1 bad len, -2 unknown id / crc mismatch */
int ml_model_apply_cmd(const uint8_t *payload, uint16_t len);

/* Bind known slot by id (uses canonical CRC). */
int ml_model_bind_id(const char *model_id);

const char *ml_model_active_id(void);
uint32_t ml_model_active_crc(void);
int ml_model_slot_count(void);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_MODEL_H */
