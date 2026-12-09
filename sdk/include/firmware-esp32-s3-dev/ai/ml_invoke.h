/*
 * S7 thin invoke iface — stub backend (real TFLite later).
 */
#ifndef ROBOTOS_ML_INVOKE_H
#define ROBOTOS_ML_INVOKE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_CMD_INFER          0x06u
#define ML_INFER_RUN          1u /* re-run last utterance buffer */
#define ML_INFER_GOLDEN       2u /* embedded vector → known class */
#define ML_INFER_SET_TAU      3u /* payload: tau_q15 LE u16 */
#define ML_INFER_GET_TAU      4u /* ack detail: tau_q15=N */
/* STREAM Mel hop knobs (Sound / Always — centroid classify).
 * SET payload: hop_n u8, debounce_n u8.
 * GET ack: stream_hop=N debounce=D. */
#define ML_INFER_SET_STREAM   5u
#define ML_INFER_GET_STREAM   6u
#define ML_INFER_STREAM_HOP_DEFAULT      10u
#define ML_INFER_STREAM_DEBOUNCE_DEFAULT 2u

#define ML_INFER_N_CLASSES    5u
#define ML_INFER_CLASS_NONE   0xFFFFu
#define ML_INFER_GOLDEN_CLASS 1u /* "stop" */
#define ML_INFER_SCORE_TAU_Q15 16384u /* 0.5 default */
#define ML_INFER_SCORE_TAU_MIN 3277u  /* ~0.1 */
#define ML_INFER_SCORE_TAU_MAX 29491u /* ~0.9 */

#define ML_INFER_PROBS_MAX 16u

typedef struct ml_infer_result {
    uint16_t class_id;
    uint16_t score_q15;
    uint16_t invoke_ms;
    uint16_t alert; /* 1 if score >= tau */
    uint32_t sample_count;
    /* Optional softmax (DS-CNN). 0 → host uses centroid nearness / stub. */
    uint8_t n_classes;
    uint8_t probs_q8[ML_INFER_PROBS_MAX]; /* ≈ p * 255 */
} ml_infer_result_t;

uint16_t ml_infer_score_tau(void);
int ml_infer_set_score_tau(uint16_t tau_q15);

/* Peak-norm + stub KWS. Returns 0 ok, -1 empty/no model. */
int ml_invoke_stub(const int16_t *samples, int n, ml_infer_result_t *out);

/* Deterministic golden → class ML_INFER_GOLDEN_CLASS, score ≥ tau. */
int ml_invoke_golden(ml_infer_result_t *out);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_INVOKE_H */
