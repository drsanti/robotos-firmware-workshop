/*
 * S9 device graph IR — Apply (RAM) / Deploy (persist via app NVS).
 * Stock template: rgb_cmd_v1 = Mic→AFE→PttGate→Infer→LED.
 */
#ifndef ROBOTOS_ML_GRAPH_H
#define ROBOTOS_ML_GRAPH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_CMD_GRAPH            0x07u
#define ML_GRAPH_APPLY          1u
#define ML_GRAPH_DEPLOY         2u /* apply + ask app to persist */
#define ML_GRAPH_CLEAR          3u
#define ML_GRAPH_STATUS         4u
#define ML_GRAPH_PALETTE        5u /* app publishes MLPL on 0x2E */
#define ML_GRAPH_RESUME         6u /* resume current standalone graph; no NVS write */
#define ML_GRAPH_HOST_SESSION   7u /* action1 begin,2 renew,3 release; u32 LE nonce */

#define ML_GRAPH_MAGIC          0x52474C4Du /* 'MLGR' LE */
#define ML_GRAPH_SCHEMA         1u
#define ML_GRAPH_ID_MAX         16u
#define ML_GRAPH_TPL_RGB_CMD    "rgb_cmd_v1"

#define ML_GRAPH_FLAG_STANDALONE 0x0001u
#define ML_GRAPH_FLAG_ACTUATE    0x0002u /* Infer→LED */

typedef struct ml_graph_ir {
    uint16_t schema_version;
    uint16_t flags;
    uint32_t graph_hash;
    uint16_t profile_id;
    uint16_t reserved;
    uint32_t caps_required;
    char template_id[ML_GRAPH_ID_MAX];
    char afe_id[ML_GRAPH_ID_MAX];
    char model_id[ML_GRAPH_ID_MAX];
} ml_graph_ir_t;

void ml_graph_init(void);

/* Fill stock rgb_cmd_v1 IR; computes hash. */
void ml_graph_fill_rgb_cmd(ml_graph_ir_t *ir, uint16_t profile_id,
                           const char *model_id);

uint32_t ml_graph_hash(const ml_graph_ir_t *ir);

/* Validate template + caps. 0 ok, -2 reject. */
int ml_graph_validate(const ml_graph_ir_t *ir, uint32_t board_caps);

/* Apply to RAM. 0 ok. */
int ml_graph_apply(const ml_graph_ir_t *ir, uint32_t board_caps);

void ml_graph_clear(void);

const ml_graph_ir_t *ml_graph_active(void);
int ml_graph_is_active(void);
int ml_graph_wants_standalone(void);
int ml_graph_wants_actuate(void);

/* opcode | action | optional ir blob after header */
int ml_graph_apply_cmd(const uint8_t *payload, uint16_t len,
                       uint32_t board_caps, int *out_persist);

size_t ml_graph_encode(const ml_graph_ir_t *ir, uint8_t *buf, size_t cap);
int ml_graph_decode(const uint8_t *buf, size_t len, ml_graph_ir_t *out);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_GRAPH_H */
