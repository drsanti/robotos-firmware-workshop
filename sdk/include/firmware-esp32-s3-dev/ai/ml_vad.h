/*
 * S8/S18 energy VAD — onset / hangover / noise floor (no learned net).
 * Aligned with byte-flow bf_vad. Runtime knobs via ML_CMD_VAD_CFG.
 */
#ifndef ROBOTOS_ML_VAD_H
#define ROBOTOS_ML_VAD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_VAD_HANGOVER_MS_DEFAULT      380u
#define ML_VAD_MIN_MS_DEFAULT           200u
#define ML_VAD_ONSET_RATIO_DEFAULT      3.2f
#define ML_VAD_ABS_MIN_DEFAULT          120.0f
#define ML_VAD_DEBOUNCE_DEFAULT         3u
#define ML_VAD_HEAD_MARGIN_MS_DEFAULT   60u
#define ML_VAD_TAIL_MARGIN_MS_DEFAULT   80u
#define ML_VAD_COOLDOWN_MS_DEFAULT      500u
#define ML_VAD_MAX_UTT_MS_DEFAULT       1500u
#define ML_VAD_OFFSET_HOLD_X100_DEFAULT 70u /* last_voice if e >= thr×0.70 */
#define ML_VAD_ZCR_GATE_DEFAULT         60u /* ≈0.235 fraction */
#define ML_VAD_REFINE_DEFAULT           1u
#define ML_VAD_NOISE_FREEZE_DEFAULT     0u
#define ML_VAD_LOOKBACK_N               24

#define ML_CMD_VAD_CFG 0x08u

/* Flags in VAD_CFG reserved byte (payload[9]). */
#define ML_VAD_CFG_FLAG_REFINE       0x01u
#define ML_VAD_CFG_FLAG_NOISE_FREEZE 0x02u

typedef struct ml_vad_hist {
    float energy;
    uint8_t zcr;
} ml_vad_hist_t;

typedef struct ml_vad {
    float noise_ema;
    float onset_ratio;
    float abs_min;
    uint8_t speaking;            /* confirmed (≥ min_ms) — telem / markers */
    uint8_t active;              /* candidate utterance (pre-confirm) */
    uint16_t hangover_ms;
    uint16_t min_ms;
    uint8_t debounce;
    uint16_t head_margin_ms;
    uint16_t tail_margin_ms;
    uint16_t cooldown_ms;       /* refractory after close; 0 = off */
    uint16_t max_utt_ms;         /* force-close if longer; 0 = no cap */
    uint8_t offset_hold_x100;    /* 50–90 → thr multiplier for last_voice */
    uint8_t zcr_gate;            /* consonant ZCR byte threshold */
    uint8_t refine_enable;       /* pass-2 endpoint refine on close */
    uint8_t noise_freeze;        /* lock noise_ema while set */
    uint8_t above_count;
    uint64_t last_voice_ns;
    uint64_t speak_start_ns;     /* lookback-adjusted acoustic start */
    uint64_t speak_confirm_ns;   /* wall time debounce fired (min_ms clock) */
    uint64_t speak_end_ns;
    uint64_t cooldown_until_ns;  /* no new onset until this time */
    uint16_t onset_lookback_ms;
    uint16_t offset_lag_ms;
    float last_energy;
    float last_threshold;
    float peak_e;                /* peak mean-abs during active utter */
    uint8_t last_zcr;
    uint16_t speech_frames;      /* frames with sustained voice (see process) */
    uint16_t hang_silence_frames;
    ml_vad_hist_t hist[ML_VAD_LOOKBACK_N];
    uint8_t hist_i;
    uint8_t hist_n;
    uint32_t last_frame_samples;
} ml_vad_t;

void ml_vad_init(ml_vad_t *v);
void ml_vad_reset(ml_vad_t *v);

int ml_vad_configure(
    ml_vad_t *v, float onset_ratio, float abs_min, uint16_t hangover_ms,
    uint16_t min_ms, uint8_t debounce, uint16_t head_margin_ms,
    uint16_t tail_margin_ms, uint16_t cooldown_ms, uint16_t max_utt_ms,
    uint8_t offset_hold_x100, uint8_t zcr_gate, uint8_t refine_enable,
    uint8_t noise_freeze);

/*
 * Payload (LE):
 *   [0] opcode 0x08
 *   [1] onset_x10
 *   [2..3] abs_min  [4..5] hangover  [6..7] min_ms
 *   [8] debounce  [9] flags (refine|noise_freeze)  [10..11] head  [12..13] tail
 *   optional [14..15] cooldown_ms  [16..17] max_utt_ms
 *   optional [18] offset_hold_x100  [19] zcr_gate
 */
int ml_vad_apply_cmd(ml_vad_t *v, const uint8_t *payload, uint16_t len);

/*
 * Returns:
 *   +1 confirmed onset (speaking latched; open gate)
 *   -1 confirmed offset (close gate / commit utter)
 *    0 no edge
 * Short candidates that die before min_ms never latch speaking (no markers).
 */
int ml_vad_process(ml_vad_t *v, const int16_t *samples, int n,
                   uint64_t now_ns);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_VAD_H */
