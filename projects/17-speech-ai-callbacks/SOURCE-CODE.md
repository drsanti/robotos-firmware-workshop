# 17 — Speech AI Callbacks: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Map recognized command-class keywords to visual and audio actions. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Dynamic class discovery and stable action mapping are distinct responsibilities.

**Prerequisites:** Basic C and [Speech AI Inference](../16-speech-ai-inference/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Create KWS service"]
    N1["Discover command classes"]
    N2["Bind stable IDs"]
    N3["Filter event kind"]
    N4["LED LCD and audio feedback"]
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

Read active package after service creation and register a callback for each class with role COMMAND. Background classes are not registered.

### 4.2 Data path and processing

on_keyword_cb accepts ENTER/RECOGNITION, increments hits, saves class ID and requests audio. Map red/stop to red, green/start to green, blue/next to blue, off to zero RGB, other command to yellow.

### 4.3 Output and coordination

bsp_led_rgb is called from the callback; the main loop renders a banner based on shared RGB and text. audio_task separately submits three 256-frame 880 Hz sine chunks followed by six silence chunks.

### 4.4 Runtime behavior

The app relies on the active model and its recognition event policy, not a hard-coded word count. Main display loop delays 100 ms.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
if (pkg.classes[i].role == RB_AI_ROLE_COMMAND) {
    rb_ai_sub_t *sub = NULL;
    (void)rb_ai_on_class_id(ai, pkg.classes[i].class_id, on_keyword_cb, NULL, &sub);
}
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_ai_get_active_package()` | Discover class IDs and roles. |
| `rb_ai_on_class_id()` | Subscribe to a stable class ID. |
| `bsp_led_rgb()` | Set board RGB channels. |

Further reading: [AI runtime](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai.h), [AI service](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai_service.h), [event contract](../../sdk/docs/MODEL-EVENT-CONTRACT.md), [model provenance](../../models/README.md).

## 6. Engineering principles

A mapping layer decouples vocabulary from output behavior. Recognition policy differs from per-inference RESULT. A 768-frame tone at 16 kHz represents 48 ms.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Speak only supported keywords and compare LED, LCD and SPEECH_CB logs. Try an unrelated word and note whether it produces a command without assuming rejection is perfect.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Active model may lack off or start/stop/next; those are aliases in app logic, not promised trained classes. Callback registration and audio writes are not checked. A single beep flag can coalesce events; shared strings are unsynchronized. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why filter by COMMAND role?
2. Why not attach every result to an actuator?
3. How would you support a new vocabulary?

## 10. Key takeaway and next steps

Dynamic class discovery and stable action mapping are distinct responsibilities. Continue to [AI Smart Controller](../18-ai-smart-controller/SOURCE-CODE.md) when appropriate for your board.
