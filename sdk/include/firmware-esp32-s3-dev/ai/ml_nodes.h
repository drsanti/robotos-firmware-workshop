/*
 * S12 — firmware-backed graph node registry (palette ≡ executor).
 * Only types listed here may appear in Studio palette / Deploy IR.
 */
#ifndef ROBOTOS_ML_NODES_H
#define ROBOTOS_ML_NODES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_NODE_ID_MAX          16u
#define ML_NODE_CAT_SENSOR      1u
#define ML_NODE_CAT_ACTUATOR    2u
#define ML_NODE_CAT_DSP         3u
#define ML_NODE_CAT_SEGMENT     4u
#define ML_NODE_CAT_ML          5u
#define ML_NODE_CAT_LOGIC       6u

#define ML_PALETTE_MAGIC        0x4C504C4Du /* 'MLPL' LE */
#define ML_PALETTE_SCHEMA       1u

typedef struct ml_node_type {
    uint8_t type_id; /* stable wire id 1..N */
    uint8_t category;
    uint16_t reserved;
    uint32_t caps_required; /* 0 = always */
    char name[ML_NODE_ID_MAX];
} ml_node_type_t;

/* Wire entry inside MLPL blob (24 bytes: 1+1+2+4+16). */
typedef struct ml_palette_entry {
    uint8_t type_id;
    uint8_t category;
    uint16_t reserved;
    uint32_t caps_required;
    char name[ML_NODE_ID_MAX];
} ml_palette_entry_t;

int ml_nodes_count(void);
const ml_node_type_t *ml_nodes_get(int index);
const ml_node_type_t *ml_nodes_find_name(const char *name);
const ml_node_type_t *ml_nodes_find_id(uint8_t type_id);

/* How many registry types this board can run. */
int ml_nodes_count_for_caps(uint32_t board_caps);

/* 0 if name is registered and caps satisfied. */
int ml_nodes_caps_ok(const char *name, uint32_t board_caps);

/*
 * Encode MLPL: magic + schema + count + entries filtered by caps.
 * Returns bytes written, 0 on fail.
 */
size_t ml_palette_encode(uint32_t board_caps, uint8_t *buf, size_t cap);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_NODES_H */
