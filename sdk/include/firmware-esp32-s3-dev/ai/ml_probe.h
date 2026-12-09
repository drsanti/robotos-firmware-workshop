/*
 * S3/S4 packed MlProbe (RSP_MSG_ML_PROBE 0x2F). Magic 'MLPR'.
 * Nodes: mic pre-AFE (1), mic post-AFE (2).
 */
#ifndef ROBOTOS_ML_PROBE_H
#define ROBOTOS_ML_PROBE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_PROBE_MAGIC           0x52504C4Du /* 'MLPR' LE */
#define ML_PROBE_SCHEMA          1u
#define ML_PROBE_NODE_MIC        1u /* alias: pre-AFE (S3 compat) */
#define ML_PROBE_NODE_MIC_PRE    1u
#define ML_PROBE_NODE_MIC_POST   2u
#define ML_PROBE_MASK_PRE        (1u << 0)
#define ML_PROBE_MASK_POST       (1u << 1)
#define ML_PROBE_MAX_SAMPLES     64u
#define ML_CMD_PROBE_SET         0x03u
#define ML_PROBE_MIN_DECIM       4u /* UART-safe default floor */

typedef struct ml_probe_cfg {
    uint8_t enabled;      /* any bit in enabled_mask */
    uint8_t enabled_mask; /* ML_PROBE_MASK_PRE | ML_PROBE_MASK_POST */
    uint8_t decim;        /* emit 1 of every N pcm callbacks; >= MIN */
    uint8_t node_id;      /* last requested node (debug / ack) */
} ml_probe_cfg_t;

typedef struct ml_probe_hdr {
    uint16_t schema_version;
    uint16_t node_id;
    uint16_t seq;
    uint16_t n_samples;
    uint8_t decim;
    uint8_t flags;
} ml_probe_hdr_t;

void ml_probe_cfg_init(ml_probe_cfg_t *c);

/* 0 ok, -1 bad len, -2 bad decim/node */
int ml_probe_apply_cmd(ml_probe_cfg_t *c, const uint8_t *payload,
                       uint16_t len);

const ml_probe_cfg_t *ml_probe_cfg(void);

/* Encode magic+hdr+samples. Returns bytes or 0. */
size_t ml_probe_encode(uint16_t node_id, uint16_t seq, uint8_t decim,
                       const int16_t *samples, uint16_t n, uint8_t *buf,
                       size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_PROBE_H */
