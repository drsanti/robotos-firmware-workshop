# 18 — AI Smart Controller: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Combine AI services, declarative action binding and an arm/disarm state. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Separate sensing, recognition, action mapping and authorization state.

**Prerequisites:** Basic C and [Speech AI Callbacks](../17-speech-ai-callbacks/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Discover modality from capabilities"]
    N1["Build action router"]
    N2["Bind classes to trigger kinds"]
    N3["Start armed service"]
    N4["Touch toggles arm and gates actions"]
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

Select IMU when present, otherwise KWS if microphone present. This is modality selection, not concurrent multimodal fusion. g_armed initially equals 1.

### 4.2 Data path and processing

IMU path loads a persisted model or trained fallback; binds shake/circle/lift/rotate to RECOGNITION callbacks. Router contract marks missing classes inactive, never remaps them.

### 4.3 Output and coordination

KWS path discovers COMMAND classes, builds up to RB_AI_MAX_ACTION_BINDINGS, maps RGB by ID/name and uses RESULT trigger. on_ctrl_action ignores results below 0.45 and all events while disarmed; updates count and UI, writes RGB only if at least one channel nonzero and LED capability exists.

### 4.4 Runtime behavior

Touch rising edge at y ≥ 178 toggles arm and calls service start/stop. Disarmed LED is dim red; armed LED is reset to black. UI redraws every eighth loop.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
if (!g_armed) return;
if (ev->kind == RB_AI_EVENT_RESULT && ev->score < 0.45f) return;
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_ai_action_router_create()` | Attach router to runtime. |
| `rb_ai_action_router_set_bindings()` | Validate declarative bindings against active model. |
| `rb_ai_service_start() / stop()` | Control acquisition/inference lifecycle. |

Further reading: [AI runtime](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai.h), [AI service](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai_service.h), [event contract](../../sdk/docs/MODEL-EVENT-CONTRACT.md), [model provenance](../../models/README.md).

## 6. Engineering principles

State machine: ARMED → touch → DISARMED → touch → ARMED. Action gating is independent of model classification. KWS RESULT can trigger repeatedly; IMU RECOGNITION is policy-filtered.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Try a supported gesture/keyword, disarm and repeat, then rearm. Observe count, state and LED. Compare modality on each board.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Start/stop and binding return codes are partly ignored. All-zero RGB does not actively write off in on_ctrl_action; the example is not a safety interlock. Do not connect hazardous actuators. Shared callback state deserves synchronization. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why choose capability instead of hard-code SKU?
2. Why do KWS and IMU use different event kinds?
3. Why is software arm not a safety-rated interlock?

## 10. Key takeaway and next steps

Separate sensing, recognition, action mapping and authorization state. Continue to [Publish Subscribe](../19-publish-subscribe/SOURCE-CODE.md) when appropriate for your board.
