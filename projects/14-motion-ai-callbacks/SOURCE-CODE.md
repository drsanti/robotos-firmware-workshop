# 14 — Motion AI Callbacks: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Bind stable gesture IDs to behavior rather than treating every score as a command. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Classifier outputs become meaningful actions only through event policy and application logic.

**Prerequisites:** Basic C and [Motion AI Inference](../13-motion-ai-inference/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Load model and start service"]
    N1["Class-ID event dispatch"]
    N2["Filter recognition or enter"]
    N3["Update page and beep request"]
    N4["Audio task and LCD loop"]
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

Fallback metadata gives idle result-only and shake/circle/lift one-shot commands with thresholds 0.55 and cooldowns 600/500/500 ms. Persisted model may override these policies.

### 4.2 Data path and processing

Register shake → on_shake, circle → on_rotate (legacy function name), lift → on_lift. Each accepts ENTER or RECOGNITION, increments its counter and selects a fixed page; shake and lift request a beep.

### 4.3 Output and coordination

audio_feedback_task owns output: 784 Hz sine for 1024 frames followed by six 256-frame silence chunks. The callback posts a flag rather than generating PCM.

### 4.4 Runtime behavior

A new touch at y ≥ 180 calls rb_ai_rearm; display updates every eighth loop. Repeated classifier results are not automatically new commands.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
(void)rb_ai_on_class_id(ai, "shake", on_shake, NULL, &sub_s);
(void)rb_ai_on_class_id(ai, "circle", on_rotate, NULL, &sub_r);
(void)rb_ai_on_class_id(ai, "lift", on_lift, NULL, &sub_l);
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_ai_on_class_id()` | Bind stable ID within active model; missing class returns ESP_ERR_NOT_FOUND. |
| `rb_ai_rearm()` | Explicitly re-arm one-shot policy. |
| `rb_ai_service_start()` | Start acquisition, inference and dispatch. |

Further reading: [AI runtime](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai.h), [AI service](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai_service.h), [event contract](../../sdk/docs/MODEL-EVENT-CONTRACT.md), [model provenance](../../models/README.md).

## 6. Engineering principles

One-shot recognition is event policy, not classifier architecture. Cooldown and rearm control when repeated recognition is meaningful. 1024/16000=64 ms tone; silence chunks add 96 ms of submitted PCM.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Observe the three gestures, repeat one, then touch rearm and compare counters and CB_* logs. Use active model classes, not old rotate descriptions.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Registration return codes are ignored; deployed models without these IDs may not trigger actions. Shared flags/counters can lose/coalesce events; a real controller should synchronize and validate subscriptions. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why bind by class ID rather than index?
2. Why use a separate audio task?
3. How does recognition differ from raw result?

## 10. Key takeaway and next steps

Classifier outputs become meaningful actions only through event policy and application logic. Continue to [Dynamic Motion Models](../15-dynamic-motion-models/SOURCE-CODE.md) when appropriate for your board.
