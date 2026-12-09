#ifndef ROBOTOS_ML_TFLITE_V2_H
#define ROBOTOS_ML_TFLITE_V2_H
#include <stddef.h>
#include <stdint.h>
#include "ml_invoke.h"
#ifdef __cplusplus
extern "C" {
#endif
#define ML_MODEL_TFLITE_KWS_V2 "tflite_kws_v2"
#define ML_MODEL_RTM2_BEGIN 6u
#define ML_MODEL_RTM2_DATA 7u
#define ML_MODEL_RTM2_COMMIT 8u
#define ML_MODEL_RTM2_INFO 9u
#define ML_MODEL_RTM2_ABORT 10u
#define ML_RTM2_MAX_BYTES (128u * 1024u - 128u)
/* Application task only, serialized with inference. Persistence uses only the
 * inactive bank of the dedicated tflm_models partition, never NVS/bootloader. */
int ml_tflite_v2_restore(void);
int ml_tflite_v2_command(const uint8_t *payload, size_t size, char *detail, size_t cap);
int ml_tflite_v2_ready(void);
unsigned ml_tflite_v2_class_count(void);
/* Thread-safe read-only runtime counters; no model buffers escape. */
int ml_tflite_v2_diagnostics(char *detail, size_t cap);
uint32_t ml_tflite_v2_crc(void);
typedef struct {char label[16];uint16_t class_id,score_q15;uint8_t color_rgb[3],color_valid;} ml_tflite_rank_t;
/* Same inference, coherent top-three metadata copied while model is locked. */
int ml_tflite_v2_invoke_ranked(const int16_t *pcm,int samples,ml_infer_result_t *out,ml_tflite_rank_t top[3],uint8_t *count);
int ml_tflite_v2_invoke(const int16_t *pcm, int samples, ml_infer_result_t *out);
int ml_tflite_v2_rgb(int index, uint8_t rgb[3]);
int ml_tflite_v2_display(int index,uint8_t rgb[3]);
int ml_tflite_v2_export_identity(uint8_t digest_out[32], uint32_t *generation_out);
int ml_tflite_v2_export_class(int index, char *label_out, size_t label_cap,
                              uint8_t *is_background, uint8_t rgb[3], uint8_t *rgb_valid);
#ifdef __cplusplus
}
#endif
#endif
