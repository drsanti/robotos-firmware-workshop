#ifndef ROBOTOS_SDK_H
#define ROBOTOS_SDK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "robotos_imu_features.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RB_SDK_ABI_VERSION 0x00010000u

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    const char *fw_version;
    const char *board_name;
    bool has_imu;
    bool has_mic;
    bool has_display;
    bool has_touch;
    bool has_audio_out;
    bool has_rgb_led;
    bool has_rtc;
    bool has_battery;
    bool has_buttons;
} rb_sdk_caps_t;

/* Query runtime board capabilities without implicit simulation.
 * Returns ESP_ERR_INVALID_ARG if out is NULL or struct_size is invalid. */
esp_err_t rb_sdk_get_caps(rb_sdk_caps_t *out);

/* Require a capability bitmask (e.g. RB_SDK_CAP_IMU); returns ESP_ERR_NOT_SUPPORTED
 * if the current board lacks the requested hardware. */
#define RB_SDK_CAP_IMU       (1u << 0)
#define RB_SDK_CAP_MIC       (1u << 1)
#define RB_SDK_CAP_DISPLAY   (1u << 2)
#define RB_SDK_CAP_TOUCH     (1u << 3)
#define RB_SDK_CAP_AUDIO_OUT (1u << 4)
#define RB_SDK_CAP_RGB_LED   (1u << 5)
#define RB_SDK_CAP_RTC       (1u << 6)
#define RB_SDK_CAP_BATTERY   (1u << 7)

esp_err_t rb_sdk_require_caps(uint32_t cap_mask);
const char *rb_sdk_version(void);

/* Bounded timestamped IMU acquisition ring buffer for independent consumers
 * (ML, UI, telemetry) without competing for the peripheral bus. */
typedef struct {
    rb_imu_sample_t *storage;
    size_t capacity;
    size_t head;
    size_t count;
    uint64_t last_push_ns;
    uint32_t drops;
    uint32_t discontinuities;
    uint64_t stale_threshold_ns;
} rb_imu_ring_t;

esp_err_t rb_imu_ring_init(rb_imu_ring_t *ring, rb_imu_sample_t *storage,
                           size_t capacity, uint64_t stale_threshold_ns);
void rb_imu_ring_reset(rb_imu_ring_t *ring);

/* Push a timestamped sample. Rejects non-finite values or non-monotonic clock
 * (records discontinuity and resets window). Overwrites oldest on full and
 * increments drops counter. */
esp_err_t rb_imu_ring_push(rb_imu_ring_t *ring, const rb_imu_sample_t *sample);

/* Copy up to max_out oldest-to-newest samples into out without consuming them
 * (snapshot for independent consumers). Checks freshness against now_ns if > 0.
 * Returns ESP_ERR_INVALID_STATE if stale or insufficient samples. */
esp_err_t rb_imu_ring_snapshot(const rb_imu_ring_t *ring, uint64_t now_ns,
                               rb_imu_sample_t *out, size_t max_out,
                               size_t *out_count);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_SDK_H */
