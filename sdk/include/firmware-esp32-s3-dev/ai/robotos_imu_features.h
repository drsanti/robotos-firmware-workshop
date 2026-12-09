#ifndef ROBOTOS_IMU_FEATURES_H
#define ROBOTOS_IMU_FEATURES_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define RB_IMU_FEATURES_ID "imu_si_50hz_100x6_v1"
#define RB_IMU_RATE_HZ 50u
#define RB_IMU_WINDOW 100u
#define RB_IMU_CHANNELS 6u
#define RB_IMU_FEATURE_COUNT (RB_IMU_WINDOW * RB_IMU_CHANNELS)
typedef struct { uint64_t t_ns; float values[RB_IMU_CHANNELS]; } rb_imu_sample_t;
/* Oldest to newest SI samples: ax,ay,az (m/s^2), gx,gy,gz (rad/s).
 * SDK-compatible 50 Hz interpolation ending at newest sample, fixed scaling,
 * clipping to +/-4, gravity retained. No allocation, global state or BSP.
 * Returns 0 on success, -1 invalid input, -2 incomplete/dropped window.
 * Output is untouched on failure; sample/output buffers must not overlap.
 * At least 95 samples spanning 1.98s, strictly increasing nonzero clock,
 * at most 3 estimated missing samples. All input values must be finite. */
int rb_imu_features_compute(const rb_imu_sample_t *samples, size_t count,
                            float output[RB_IMU_FEATURE_COUNT]);
#ifdef __cplusplus
}
#endif
#endif
