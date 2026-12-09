#ifndef ROBOTOS_IMU_H
#define ROBOTOS_IMU_H
#include <stdbool.h>
#include "robotos_tflm.h"
#include "robotos_imu_features.h"
#ifdef __cplusplus
extern "C" {
#endif
#define RB_IMU_MAX_CLASSES 16u
typedef struct {
    rb_tflm_t *runtime; /* Borrowed. Caller retains model, arena and runtime. */
    float features[RB_IMU_FEATURE_COUNT];
    float history[3][RB_IMU_MAX_CLASSES];
    uint64_t last_sample_ns, last_hit_ns;
    uint32_t background_mask;
    unsigned classes, history_count, history_next;
    bool armed, have_sample, have_hit;
} rb_imu_t;
typedef struct {
    float scores[RB_IMU_MAX_CLASSES], score;
    unsigned classes, class_index;
    bool background, hit;
} rb_imu_result_t;
/* Validates int8 [1,100,6] -> int8 [1,classes] softmax. No memory allocation.
 * Background bitmask uses model class order; at least one background class.
 * Context must not be used if init fails. Runtime/model/arena outlive context. */
esp_err_t rb_imu_init(rb_imu_t *ctx, rb_tflm_t *runtime, unsigned classes,
                       uint32_t background_mask);
/* Reset smoothing/rearm after stream interruption, clock restart or model swap. */
void rb_imu_reset(rb_imu_t *ctx);
/* Run from one owning task, >=200ms sample-clock hops, with fresh SI samples.
 * Caller owns acquisition, buffering, freshness check, all-instance ESP-NN
 * serialization, thresholds, class labels, persistence and output actions.
 * Three-score mean, one hit until background, 1s cooldown. Threshold in [0,1].
 * Does not allocate, spawn tasks, acquire USB or send actuator commands.
 * Output untouched on failure. Reset after a stream restart before invoking. */
esp_err_t rb_imu_infer(rb_imu_t *ctx, const rb_imu_sample_t *samples, size_t count,
                        float threshold, rb_imu_result_t *output);
#ifdef __cplusplus
}
#endif
#endif
