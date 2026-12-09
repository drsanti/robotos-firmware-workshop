#ifndef ROBOTOS_KWS_FEATURES_H
#define ROBOTOS_KWS_FEATURES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RB_KWS_FEATURES_ID "fft_mel_16k_49x40_v1"
#define RB_KWS_SAMPLE_RATE 16000
#define RB_KWS_CLIP_SAMPLES 16000
#define RB_KWS_FRAME_LEN 480
#define RB_KWS_FRAME_STEP 320
#define RB_KWS_FFT_LEN 512
#define RB_KWS_NUM_MEL 40
#define RB_KWS_NUM_FRAMES 49
#define RB_KWS_NUM_FEATURES (RB_KWS_NUM_FRAMES * RB_KWS_NUM_MEL)

/* Per-instance tables and working memory; allocate statically or on the heap,
 * not on a small task stack. No globals, heap allocations, IDF or board APIs.
 * One owner per context; independent contexts can be used by separate tasks. */
typedef struct {
    float window[RB_KWS_FRAME_LEN];
    float cos_table[RB_KWS_FFT_LEN / 2];
    float sin_table[RB_KWS_FFT_LEN / 2];
    uint16_t bitrev[RB_KWS_FFT_LEN];
    uint16_t fb_start[RB_KWS_NUM_MEL];
    uint16_t fb_len[RB_KWS_NUM_MEL];
    uint16_t fb_offset[RB_KWS_NUM_MEL];
    float fb_weight[1024];
    float re[RB_KWS_FFT_LEN];
    float im[RB_KWS_FFT_LEN];
    float power[RB_KWS_FFT_LEN / 2 + 1];
    uint8_t initialized;
} rb_kws_features_t;

/* Return 0 or negative errno. Initialize once before compute. */
int rb_kws_features_init(rb_kws_features_t *context);

/* 16 kHz mono int16 PCM -> row-major [49][40] float features. Short clips are
 * zero-padded, long clips use the first 16000 samples, exactly like SDK log_mel.
 * NULL PCM is valid only when samples=0 (silence). Output must hold >=1960
 * floats. Context, PCM and output buffers must not overlap.
 * This function does not resample, select an utterance, or peak-normalize. */
int rb_kws_features_compute(rb_kws_features_t *context, const int16_t *pcm,
                            size_t samples, float *output, size_t output_count);

#ifdef __cplusplus
}
#endif
#endif
