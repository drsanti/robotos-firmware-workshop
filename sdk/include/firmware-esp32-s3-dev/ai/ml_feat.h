/*
 * Packed Mel feature patch (RSP_MSG_ML_FEAT 0x30). Magic 'MLFT'.
 * Mean log-Mel over refined utter — thumbnail for Studio MelLive.
 */
#ifndef ROBOTOS_ML_FEAT_H
#define ROBOTOS_ML_FEAT_H

#include <stddef.h>
#include <stdint.h>

#include "afe_speech_v1_mel.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ML_FEAT_MAGIC   0x54464C4Du /* 'MLFT' LE */
#define ML_FEAT_SCHEMA  1u
#define ML_FEAT_FLAG_REFINED 0x0001u

typedef struct ml_feat_hdr {
    uint16_t schema_version;
    uint16_t n_mels;
    uint16_t n_frames;
    uint16_t utter_ms;
    uint16_t flags;
    uint16_t seq;
} ml_feat_hdr_t;

/** Encode magic + hdr + mean_u8[n_mels]. Returns bytes or 0. */
size_t ml_feat_encode(uint16_t seq, uint16_t n_frames, uint16_t utter_ms,
                      uint16_t flags, const uint8_t *mean_u8, uint16_t n_mels,
                      uint8_t *buf, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_FEAT_H */
