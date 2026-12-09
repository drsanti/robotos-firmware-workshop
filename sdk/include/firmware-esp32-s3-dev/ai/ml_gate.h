/*
 * Record / listen gate — PTT (host/BOOT) or VAD mode (S8).
 * MlCmd opcode ML_CMD_GATE (0x04).
 */
#ifndef ROBOTOS_ML_GATE_H
#define ROBOTOS_ML_GATE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_CMD_GATE           0x04u

#define ML_GATE_DISARM        0u
#define ML_GATE_ARM           1u
#define ML_GATE_PRESS         2u /* host PTT down */
#define ML_GATE_RELEASE       3u /* host PTT up */
#define ML_GATE_VAD_ONSET     4u /* lab: force VAD open */
#define ML_GATE_VAD_OFFSET    5u /* lab: force VAD close */

#define ML_GATE_MODE_HOST     0u
#define ML_GATE_MODE_BTN      1u
#define ML_GATE_MODE_VAD      2u
/** Continuous stream — MicPcm + hop Mel, no speech utter gate (S20). */
#define ML_GATE_MODE_STREAM   3u

#define ML_GATE_MAX_MS_DEFAULT 2000u
#define ML_GATE_MAX_MS_CAP     2000u

typedef struct ml_gate {
    uint8_t armed;
    uint8_t open;
    uint8_t mode;
    uint8_t btn_prev;
    uint16_t max_ms;
    uint32_t open_samples;
    uint64_t open_ns;
    uint16_t utter_seq;
} ml_gate_t;

void ml_gate_init(ml_gate_t *g);

int ml_gate_apply_cmd(ml_gate_t *g, const uint8_t *payload, uint16_t len);

int ml_gate_poll_btn(ml_gate_t *g, uint32_t buttons, uint64_t now_ns);

int ml_gate_poll_timeout(ml_gate_t *g, uint64_t now_ns);

void ml_gate_note_samples(ml_gate_t *g, int n);

/* Used by VAD path / lab force. Returns 1 if state changed. */
int ml_gate_force_open(ml_gate_t *g, uint64_t now_ns);
int ml_gate_force_close(ml_gate_t *g);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_GATE_H */
