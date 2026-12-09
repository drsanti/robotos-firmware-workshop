/*
 * S1 stock ML profiles (stubs) + config hash.
 */
#ifndef ROBOTOS_ML_PROFILE_H
#define ROBOTOS_ML_PROFILE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ML_CMD_SELECT         0x02u

#define ML_PROFILE_NONE       0u
#define ML_PROFILE_STUB_PTT   1u
#define ML_PROFILE_STUB_VAD   2u
/** Continuous MicPcm + hop Mel — no speech VAD (S20). */
#define ML_PROFILE_STREAM     3u
#define ML_PROFILE_COUNT      3u

/* 0 = ok, -1 = bad len, -2 = unknown profile id */
int ml_profile_select(uint16_t profile_id);

uint16_t ml_profile_active(void);

/* "ptt" | "vad" | "always" | "" */
const char *ml_profile_listen_policy(void);

/* Stable hash of active profile selection (0 when none). */
uint32_t ml_profile_config_hash(void);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_ML_PROFILE_H */
