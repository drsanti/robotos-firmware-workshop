/*
 * Host-fitted nearest-centroid head (mel-mean u8 + per-class LED RGB).
 */
#ifndef ROBOTOS_ML_CENTROIDS_H
#define ROBOTOS_ML_CENTROIDS_H

#include <stdint.h>

#include "afe_speech_v1_mel.h"
#include "ml_invoke.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ML_CENTROID_MAX_CLASS 5u
#define ML_CENTROID_KIND_MEL  1u /* u8[AFE_MEL_N_MELS] */

int ml_centroids_set_mel(uint8_t n_classes, const uint8_t rgb[][3],
                         const uint8_t *mel_flat /* n * AFE_MEL_N_MELS */);
void ml_centroids_clear(void);
int ml_centroids_ready(void);
uint8_t ml_centroids_n_classes(void);

/* Packed blob for NVS standalone boot (app owns nvs_set_blob). */
typedef struct ml_centroids_blob {
    uint8_t n;
    uint8_t rgb[ML_CENTROID_MAX_CLASS][3];
    uint8_t mel[ML_CENTROID_MAX_CLASS][AFE_MEL_N_MELS];
} ml_centroids_blob_t;

int ml_centroids_export(ml_centroids_blob_t *out);
int ml_centroids_import(const ml_centroids_blob_t *in);

/* 0 ok — writes LED for class_id when fitted. */
int ml_centroids_led(uint16_t class_id, uint8_t *r, uint8_t *g, uint8_t *b);

int ml_invoke_centroids(const int16_t *samples, int n, ml_infer_result_t *out);

/** Classify from a precomputed mean log-Mel (STREAM hop-infer / S20). */
int ml_invoke_centroids_mean(const uint8_t mean[AFE_MEL_N_MELS],
                             ml_infer_result_t *out);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_CENTROIDS_H */
