/*
 * TFLite product slot shim (S22a) — calls lib_dscnn_kws.
 * Backend id stays tflite_micro / model slot tflite_kws_v1.
 * Native INT8 twin first; esp-tflite-micro may wrap the same Mel later.
 */
#ifndef ROBOTOS_ML_TFLITE_H
#define ROBOTOS_ML_TFLITE_H

#include "ml_invoke.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 1 when lib_dscnn_kws is inited and the active model bind is tflite_kws_v1.
 * Keeps centroid_mel as classroom default until the DS-CNN slot is bound.
 */
int ml_tflite_ready(void);

/** Run DS-CNN KWS via lib_dscnn_kws. Returns 0 ok, -1 if not ready. */
int ml_invoke_tflite(const int16_t *samples, int n, ml_infer_result_t *out);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_TFLITE_H */
