#ifndef ROBOTOS_AI_PROTO_H
#define ROBOTOS_AI_PROTO_H

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "robotos_ai.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RB_AI_EVENT_SCHEMA_ID "robotos.ai.v1.ClassificationEvent"

/* Encode an rb_ai_event_t into a nanopb robotos_envelope_v1_Envelope byte buffer
 * (with schema_id = RB_AI_EVENT_SCHEMA_ID). */
esp_err_t rb_ai_proto_encode_envelope(const rb_ai_event_t *event,
                                      const char *publisher_uuid,
                                      uint8_t *out_buf, size_t out_cap,
                                      size_t *out_len);

/* Decode a nanopb robotos_envelope_v1_Envelope byte buffer back into rb_ai_event_t.
 * Rejects mismatched schema_id or malformed wire data. */
esp_err_t rb_ai_proto_decode_envelope(const uint8_t *buf, size_t len,
                                      rb_ai_event_t *out_event,
                                      char *out_publisher_uuid, size_t uuid_cap);

#ifdef __cplusplus
}
#endif

#endif /* ROBOTOS_AI_PROTO_H */
