/*
 * Pre-roll ring — keep ~300 ms of post-AFE audio so VAD onset isn't clipped.
 */
#ifndef ROBOTOS_ML_PREROLL_H
#define ROBOTOS_ML_PREROLL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_PREROLL_MS       300u
#define ML_PREROLL_RATE_HZ  16000u
#define ML_PREROLL_SAMPLES  ((ML_PREROLL_RATE_HZ * ML_PREROLL_MS) / 1000u) /* 4800 */

typedef struct ml_preroll {
    int16_t buf[ML_PREROLL_SAMPLES];
    uint16_t w;     /* next write index */
    uint16_t filled; /* min(n_written, ML_PREROLL_SAMPLES) */
} ml_preroll_t;

void ml_preroll_init(ml_preroll_t *p);
void ml_preroll_reset(ml_preroll_t *p);
void ml_preroll_push(ml_preroll_t *p, const int16_t *s, int n);

/* Oldest-first copy into out; returns sample count (0..ML_PREROLL_SAMPLES). */
uint16_t ml_preroll_copy(const ml_preroll_t *p, int16_t *out, uint16_t cap);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_PREROLL_H */
