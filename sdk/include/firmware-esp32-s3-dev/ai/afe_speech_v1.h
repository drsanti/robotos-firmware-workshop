/*
 * afe_speech_v1 — locked speech front-end (16 kHz mono).
 * HPF 100 Hz → pre-emphasis α=0.97 → LPF 7.5 kHz.
 * PeakNorm is utterance-scoped (infer/collect gate); not applied here.
 */
#ifndef ROBOTOS_AFE_SPEECH_V1_H
#define ROBOTOS_AFE_SPEECH_V1_H

#include "middleware/sound/biquad.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AFE_SPEECH_V1_ID      "afe_speech_v1"
#define AFE_SPEECH_V1_HPF_HZ  100.0f
#define AFE_SPEECH_V1_PREEMPH 0.97f
#define AFE_SPEECH_V1_LPF_HZ  7500.0f
#define AFE_SPEECH_V1_Q       0.707f

typedef struct afe_speech_v1 {
    rb_sfx_biquad_t hpf;
    rb_sfx_biquad_t lpf;
    float preemph_z;
} afe_speech_v1_t;

void afe_speech_v1_init(afe_speech_v1_t *a);

/* Process n int16 samples; in and out may alias. */
void afe_speech_v1_process(afe_speech_v1_t *a, const int16_t *in,
                           int16_t *out, int n);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_AFE_SPEECH_V1_H */
