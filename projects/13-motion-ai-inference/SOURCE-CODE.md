# 13 — Motion AI Inference: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Use the high-level AI service to classify live IMU data. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Use high-level service APIs while respecting actual model metadata.

**Prerequisites:** Basic C and [FreeRTOS Multitasking](../12-freertos-multitasking/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Capability check"]
    N1["Create fallback package"]
    N2["Load persisted model or fallback"]
    N3["Subscribe to results and start service"]
    N4["Render scores and latency"]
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

The embedded trained 4-class package describes idle/shake/circle/lift, 50 Hz input, 100 samples, 200 ms hop, 64 KiB arena, SHA-256 and per-class roles/policies. It is a fallback, not necessarily the active model.

### 4.2 Data path and processing

rb_ai_service_create initializes the service, rb_ai_service_load_partition reads tflm_models (public API specifies validation and rollback; fallback when empty), then rb_ai_on_result attaches callback before start. Each step is checked.

### 4.3 Output and coordination

on_motion_result copies the event and prints class score and preprocessing/inference durations. The active package is queried once for labels.

### 4.4 Runtime behavior

The main loop renders the latest event and up to four scores, highlights tensor_index, and delays 250 ms. Acquisition and inference are managed by the service, not an explicit ring in this application.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
if (err == ESP_OK) err = rb_ai_service_load_partition(g_svc, "tflm_models");
if (err == ESP_OK) err = rb_ai_on_result(rb_ai_service_get_ai(g_svc), on_motion_result, NULL, &sub);
if (err == ESP_OK) err = rb_ai_service_start(g_svc);
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_ai_service_create()` | Configure modality, arena and fallback. |
| `rb_ai_service_load_partition()` | Load validated persisted model. |
| `rb_ai_on_result()` | Register result callback. |
| `rb_ai_get_active_package()` | Read metadata for actual loaded model. |

Further reading: [AI runtime](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai.h), [AI service](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai_service.h), [event contract](../../sdk/docs/MODEL-EVENT-CONTRACT.md), [model provenance](../../models/README.md).

## 6. Engineering principles

100 samples / 50 Hz = 2 s nominal window; 200 ms hop = 10 new samples and 90% overlap for the fallback configuration. Inference compute latency is not the entire recognition latency; score is not measured accuracy.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Observe idle then shake, circle and lift with the fallback if active; read the actual model ID and compare score distribution and latency. A deployed model may have different classes.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

UI only shows four bars; metadata can differ for a deployed model. Event struct is shared with the UI using a volatile flag, which is not atomic snapshot protection. No accuracy claim follows from a high score. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. What is a model package versus a model tensor?
2. Why is hop shorter than window?
3. Why is infer_us not gesture-to-action latency?

## 10. Key takeaway and next steps

Use high-level service APIs while respecting actual model metadata. Continue to [Motion AI Callbacks](../14-motion-ai-callbacks/SOURCE-CODE.md) when appropriate for your board.
