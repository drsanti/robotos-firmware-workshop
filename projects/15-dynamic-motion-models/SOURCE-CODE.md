# 15 — Dynamic Motion Models: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Explore metadata-driven embedded model replacement and invalid-model handling. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Dynamic model deployment requires validation, compatible metadata and explicit policy.

**Prerequisites:** Basic C and [Motion AI Callbacks](../14-motion-ai-callbacks/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Create AI runtime and 64 KiB arena"]
    N1["Load trained 4c model"]
    N2["Acquire IMU and feed windows"]
    N3["Touch selects new package"]
    N4["Validate swap and display generation"]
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

build_package clears metadata and sets IMU feature profile, 50 Hz, 100-sample window, 200 ms hop and SHA-256. Index 0 is trained 4c; indexes 1–3 use structural 2c/3c/5c demo artifacts. Classes carry stable IDs, tensor indexes, roles and policies.

### 4.2 Data path and processing

swap_to calls rb_ai_load_embedded; only on ESP_OK does it change active index and button styles. Public contract preserves prior model on validation failure, increments generation on successful load, invalidates stale queued events.

### 4.3 Output and coordination

Bad button constructs invalid bytes with digest verification disabled to exercise structural validation. It logs BAD_SWAP_REJECTED unconditionally, so check rc rather than trusting the message alone.

### 4.4 Runtime behavior

imu_acq_task uses 128-slot ring, timestamped six-axis samples, snapshot of 100 every tenth tick, and vTaskDelayUntil with 20 ms period. Feed only complete snapshots; result callback copies event for UI.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
esp_err_t rc = rb_ai_load_embedded(g_ai, &pkg);
if (rc == ESP_OK) {
    g_active_idx = idx;
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_ai_create()` | Configure caller-owned aligned tensor arena and async dispatch. |
| `rb_ai_load_embedded()` | Validate and transactionally activate package. |
| `rb_imu_ring_snapshot()` | Request recent timestamped sample window. |
| `rb_ai_feed_imu()` | Feed complete samples from task context. |

Further reading: [AI runtime](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai.h), [AI service](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai_service.h), [event contract](../../sdk/docs/MODEL-EVENT-CONTRACT.md), [model provenance](../../models/README.md).

## 6. Engineering principles

4c trained: idle/shake/circle/lift. 2c structural: rotate/shake, no background; rotate transition, shake one-shot explicitly allowed. 3c: idle background, rotate/shake transitions. 5c adds walk/run transitions. A two-class softmax always distributes score across known labels; it cannot reliably reject unseen motion. Demo models were not trained on human recordings.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Select 4c, 2c, 3c, 5c and record generation and classes; press Bad and verify nonzero return plus continued previous-model results. Compare behavior on stillness without treating demo classifications as accurate.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Model swap and async event/UI handoff deserve synchronization review. The old cached UI event can remain visible briefly; do not confuse it with current generation. Structural demo models do not demonstrate validated gesture accuracy. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why include metadata and digest?
2. What is generation for?
3. Why is no-background softmax not unknown rejection?

## 10. Key takeaway and next steps

Dynamic model deployment requires validation, compatible metadata and explicit policy. Continue to [Speech AI Inference](../16-speech-ai-inference/SOURCE-CODE.md) when appropriate for your board.
