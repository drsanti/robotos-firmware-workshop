#ifndef ROBOTOS_SPEECH_H
#define ROBOTOS_SPEECH_H
#include "rb.h"
#include "middleware/sound/mic.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {rb_node_t *node;rb_mic_t *mic;rb_pub_t *pcm_publisher;void (*led)(void *user,uint8_t r,uint8_t g,uint8_t b);void *user;} rb_speech_config_t;
typedef struct {char label[16];uint16_t class_id,score_q15;uint8_t color_rgb[3],color_valid;} rb_speech_rank_t;
/* Snapshot-only owner, not a session token or permission to take control. */
typedef enum {RB_SPEECH_CONTROL_UNKNOWN=0,RB_SPEECH_CONTROL_DEVICE=1,RB_SPEECH_CONTROL_HOST=2} rb_speech_control_owner_t;
typedef struct {rb_speech_rank_t top[3];uint8_t top_count;uint64_t result_ns;char label[16];uint32_t inferences,dropped;uint16_t class_id,score_q15,invoke_ms;uint8_t ready,armed,color_rgb[3],color_valid,class_count;uint16_t threshold_q15;uint8_t control_owner;} rb_speech_snapshot_t;
/* One service per application. Borrows the node, capture instance and publisher.
 * Owns a bounded PSRAM PCM queue and one ML task. Never opens I2S/USB itself.
 * Call once after NVS, the serial node and the existing capture are initialized.
 * LED callback must enqueue an action for the application's hardware owner. */
int rb_speech_init(const rb_speech_config_t *config);
/* Nonblocking capture tap; returns -2 and counts dropped blocks when full. */
int rb_speech_feed_pcm(const int16_t *samples,size_t count);
/* Existing application MicCmd and CmdAck handlers delegate here. */
int rb_speech_mic_command(const uint8_t *payload,uint16_t size);
void rb_speech_ack_detail(uint8_t type,char *out,size_t cap);
void rb_speech_manual_led(void);
int rb_speech_set_enabled(int enable);
int rb_speech_set_threshold(uint16_t value,int persist);
void rb_speech_get_snapshot(rb_speech_snapshot_t *out);
typedef void (*rb_speech_result_cb_t)(void *user, const float *scores,
                                      uint8_t class_count, uint16_t class_id,
                                      const char *label, uint32_t invoke_ms,
                                      uint8_t alert);
/* Optional recognition callback (decoupled from LED/node). Invoked from speech
 * worker task after ml_tflite_v2_invoke completes with full score vector. */
void rb_speech_set_result_cb(rb_speech_result_cb_t cb, void *user);
int rb_speech_get_model_identity(uint8_t digest_out[32], uint32_t *generation_out,
                                 uint8_t *class_count_out);
int rb_speech_get_class_info(int index, char *label_out, size_t label_cap,
                             uint8_t *is_background, uint8_t rgb[3], uint8_t *rgb_valid);
#ifdef __cplusplus
}
#endif
#endif
