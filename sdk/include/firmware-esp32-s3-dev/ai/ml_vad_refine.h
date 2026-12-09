/*
 * Pass-2 non-causal VAD endpoint refine (byte-flow bf_rec_vad_refine_endpoints).
 * Acoustic speech region + user head/tail margins (from ML_CMD_VAD_CFG).
 */
#ifndef ROBOTOS_ML_VAD_REFINE_H
#define ROBOTOS_ML_VAD_REFINE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_VAD_REFINE_CHUNK      256  /* ~16 ms @ 16 kHz */
#define ML_VAD_REFINE_MAX_FRAMES 128  /* ~2.0 s */

typedef struct ml_vad_refine_result {
    int start; /* inclusive sample index in buffer */
    int end;   /* exclusive sample index in buffer */
    uint16_t trim_head_ms;
    uint16_t trim_tail_ms;
} ml_vad_refine_result_t;

/*
 * Refine [0, n). head_margin_ms / tail_margin_ms are user knobs (VAD_CFG) —
 * lead/trail pad around the acoustic speech region so tuners can fine-tune A/B.
 * Returns: 0 = refined region in out; 1 = keep EnergyVad (no change);
 *         -1 = error.
 */
int ml_vad_refine_endpoints(const int16_t *samples, int n, float noise_floor,
                            uint16_t head_margin_ms, uint16_t tail_margin_ms,
                            ml_vad_refine_result_t *out);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_VAD_REFINE_H */
