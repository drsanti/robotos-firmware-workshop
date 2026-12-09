#ifndef ROBOTOS_TFLM_H
#define ROBOTOS_TFLM_H

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RB_TFLM_ALIGNMENT 16u
#define RB_TFLM_MAX_DIMS 6u

typedef struct rb_tflm rb_tflm_t;

typedef struct {
    const void *model;
    size_t model_bytes;
    void *arena;
    size_t arena_bytes;
} rb_tflm_config_t;

typedef enum {
    RB_TFLM_FLOAT32,
    RB_TFLM_INT8,
    RB_TFLM_UINT8,
    RB_TFLM_INT16,
    RB_TFLM_INT32,
} rb_tflm_type_t;

typedef struct {
    void *data;
    size_t bytes;
    rb_tflm_type_t type;
    size_t rank;
    int32_t dims[RB_TFLM_MAX_DIMS];
    float scale;
    int32_t zero_point;
} rb_tflm_tensor_t;

/* Model and arena are borrowed, 16-byte aligned, non-overlapping, and must
 * outlive the handle. Model bytes must remain immutable. Failed create sets
 * *out=NULL; the arena may have been modified. No model/arena is freed here.
 * Use one owning task, or serialize ALL calls (including direct tensor access)
 * across instances: ESP-NN kernels may share scratch-buffer state.
 * Call from task context, never from an ISR/audio capture callback. */
esp_err_t rb_tflm_create(const rb_tflm_config_t *config, rb_tflm_t **out);
void rb_tflm_destroy(rb_tflm_t *runtime);

size_t rb_tflm_input_count(const rb_tflm_t *runtime);
size_t rb_tflm_output_count(const rb_tflm_t *runtime);
size_t rb_tflm_arena_used(const rb_tflm_t *runtime);

/* Tensor data points into the caller's arena and expires at destroy.
 * Input data is writable. Treat output data as read-only, valid after invoke.
 * The tensor descriptor itself is copied into *out. */
esp_err_t rb_tflm_input(rb_tflm_t *runtime, size_t index, rb_tflm_tensor_t *out);
esp_err_t rb_tflm_output(rb_tflm_t *runtime, size_t index, rb_tflm_tensor_t *out);
esp_err_t rb_tflm_invoke(rb_tflm_t *runtime);
esp_err_t rb_tflm_reset(rb_tflm_t *runtime);

/* Optional conversion helpers for float32 / int8 / uint8 tensors only.
 * Count must match the entire tensor. Uses the model's scale and zero point,
 * rounds and saturates quantized inputs; rejects nonfinite input values.
 * These functions do not perform audio preprocessing or output softmax. */
esp_err_t rb_tflm_write_input_f32(rb_tflm_t *runtime, size_t index,
                                 const float *values, size_t count);
esp_err_t rb_tflm_read_output_f32(rb_tflm_t *runtime, size_t index,
                                 float *values, size_t count);

/* Global serialization lock shared across all TFLM / ESP-NN instances
 * (IMU, Speech, custom AI) to protect shared ESP-NN scratch state. */
void rb_tflm_global_lock(void);
void rb_tflm_global_unlock(void);

#ifdef __cplusplus
}
#endif
#endif
