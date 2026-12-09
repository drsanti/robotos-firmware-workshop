/*
 * Packed MlEvent on RSP_MSG_ML_EVENT (0x2E). Magic 'MLEV'.
 * Schema 2 adds infer fields (class/score/invoke_ms).
 */
#ifndef ROBOTOS_ML_EVENT_H
#define ROBOTOS_ML_EVENT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_EVENT_MAGIC        0x56454C4Du /* 'MLEV' LE */
#define ML_EVENT_SCHEMA       2u
#define ML_EVT_UTTER_START    1u
#define ML_EVT_UTTER_END      2u
#define ML_EVT_INFER          3u
#define ML_EVT_VAD_TELEM      4u /* slow scalars: energy / noise / thr */
/* Pass-2 bounds SoT (EnergyVad → refine):
 *   class_id  = startDeltaMs as i16 bits (refinedStart − energyVadStart)
 *   score_q15 = endDeltaMs   as i16 bits (refinedEnd − energyVadEnd)
 *   invoke_ms = refined_dur_ms; sample_count = refined_n
 *   flags    |= ML_EVT_FLAG_REFINED
 * Negative startDelta = pull A earlier; positive = push A later. */
#define ML_EVT_VAD_BOUNDS     5u
/* Mean log-Mel ready: sample_count=n_frames, class_id=n_mels,
 * score_q15 unused, invoke_ms=utter_ms; blob follows as RSP_MSG_ML_FEAT. */
#define ML_EVT_MEL_FEATS      6u
#define ML_EVT_FLAG_ALERT     0x0001u
#define ML_EVT_FLAG_SPEAKING  0x0002u
#define ML_EVT_FLAG_REFINED   0x0004u

typedef struct ml_event {
    uint16_t schema_version;
    uint16_t type;
    uint16_t seq;
    uint16_t profile_id;
    uint32_t sample_count;
    uint16_t flags;
    uint16_t class_id;   /* INFER; 0xFFFF = none */
    uint16_t score_q15;  /* INFER */
    uint16_t invoke_ms;  /* INFER */
} ml_event_t;

size_t ml_event_encode(const ml_event_t *ev, uint8_t *buf, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_EVENT_H */
