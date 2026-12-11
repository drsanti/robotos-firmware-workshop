# 20 — AI Event Telemetry: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Publish canonical AI classification events from the device to a host. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. A typed AI event contract connects Edge AI firmware to host applications.

**Prerequisites:** Basic C and [Publish Subscribe](../19-publish-subscribe/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Create serial node and ML publisher"]
    N1["Select IMU or KWS service"]
    N2["Subscribe to result events"]
    N3["Encode protobuf envelope"]
    N4["Publish framed bytes and update UI"]
    N0 --> N1
    N1 --> N2
    N2 --> N3
    N3 --> N4
```

The diagram is a conceptual reading order; consult the walkthrough for loops, branches and concurrent execution. It is not a timing or scheduling guarantee.

## 3. Project structure and dependencies

- [main/main.c](main/main.c): application entry point and project-specific logic.
- [CMakeLists.txt](CMakeLists.txt) and [main/CMakeLists.txt](main/CMakeLists.txt): ESP-IDF project and component registration with the shared SDK under ../../sdk.
- [sdkconfig.defaults](sdkconfig.defaults): target and default runtime/build settings. Use the existing board preset rather than manually editing these files.
- [partitions.csv](partitions.csv): model-capable flash layout, including tflm_models.
- [Public SDK API](../../sdk/API.md): public interfaces; implementation details of prebuilt archives are outside this walkthrough.

## 4. Source code walkthrough

### 4.1 Initialization and state

Initialize transport and node with 1000 ms heartbeat; rb_pub_init uses RSP_MSG_ML_EVENT, 0x2E, not the older 0x70 RBAE payload described in stale docs.

### 4.2 Data path and processing

IMU path constructs trained fallback metadata and loads tflm_models; KWS uses mic gain 75. Both subscribe via rb_ai_on_result before start. IMU wins if both capabilities present.

### 4.3 Output and coordination

on_ai_publish allocates a 384-byte local envelope buffer, encodes event plus board name, publishes if encoding succeeds and length >0, then updates displayed count, last score and label. Framed rb_log sends human-readable context.

### 4.4 Runtime behavior

Main loop polls node and refreshes LCD every tenth iteration, delays 20 ms. Host decoder understands the canonical envelope; it need not see raw sensor samples.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
if (rb_ai_proto_encode_envelope(ev, bsp_hw_model(), env_buf, sizeof(env_buf), &env_len) == ESP_OK &&
    env_len > 0u) {
    (void)rb_publish(&g_ai_pub, env_buf, (uint16_t)env_len);
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_ai_proto_encode_envelope()` | Serialize event into canonical protobuf envelope. |
| `rb_ai_on_result()` | Subscribe to result stream. |
| `rb_publish()` | Send typed encoded payload. |
| `rb_spin_once()` | Service serial node. |

Further reading: [AI runtime](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai.h), [AI service](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai_service.h), [event contract](../../sdk/docs/MODEL-EVENT-CONTRACT.md), [model provenance](../../models/README.md).

## 6. Engineering principles

Protobuf serializes structured fields into a schema-based binary format; COBS/CRC provide transport framing/integrity separately. Event metadata includes model identity, generation, sequence, clock domain, score and timing at the public API level. Verify encoded fields with the contract, not assumptions about raw structs.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Run python tools/host_event_monitor.py --port YOUR_PORT from repo root. Move WS28P or speak a supported keyword on ES3C28P; compare host event and LCD. Result stream can include background or idle.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

g_pub_cnt counts successful encodes followed by attempted publish, not confirmed delivery. Shared UI fields can be inconsistent across updates. Monotonic event time is not Unix wall time. This is USB-serial telemetry, not MQTT or cloud networking. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why encode an envelope instead of memcpy a C struct?
2. What is the difference between score and a recognition event?
3. Why must a host interpret clock domain and generation?

## 10. Key takeaway and next steps

A typed AI event contract connects Edge AI firmware to host applications. Compare the firmware event contract with the needs of a host-side dashboard or backend application.
