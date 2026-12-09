/*
 * afe_speech_v1_mel — log-Mel mean over a refined utterance (16 kHz).
 *
 * Recipe (locked for FW↔host golden):
 *   n_fft=256, hop=160 (10 ms), Hann win=256, n_mels=40, fmin=20, fmax=8000
 *   peak-norm utter → frames → power DFT → triangular Mel → log10(1+p) → mean
 *
 * Output: u8[n_mels] display-scaled mean (0..255). Same math lives in Studio
 * `src/audio/logMel.ts` for host golden overlay.
 */
#ifndef ROBOTOS_AFE_SPEECH_V1_MEL_H
#define ROBOTOS_AFE_SPEECH_V1_MEL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AFE_MEL_ID          "afe_speech_v1_mel"
#define AFE_MEL_SR_HZ       16000
#define AFE_MEL_N_FFT       256
#define AFE_MEL_HOP         160
#define AFE_MEL_N_MELS      40
#define AFE_MEL_FMIN_HZ     20.0f
#define AFE_MEL_FMAX_HZ     8000.0f

/**
 * Compute mean log-Mel over int16 mono PCM @ 16 kHz.
 * Writes n_mels bytes into out_u8 (clamped 0..255).
 * Returns frame count used, or 0 on bad input / too short.
 */
int afe_speech_v1_mel_mean_u8(const int16_t *pcm, int n, uint8_t *out_u8,
                              int n_mels);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_AFE_SPEECH_V1_MEL_H */
