# 16 — Speech AI Inference: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Observe on-device keyword spotting and live microphone level. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. The service exposes classification and diagnostics without exposing private model implementation.

**Prerequisites:** Basic C and [Dynamic Motion Models](../15-dynamic-motion-models/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Check microphone"]
    N1["Create KWS service"]
    N2["Subscribe and start"]
    N3["Read active metadata and audio level"]
    N4["Render results and diagnostics"]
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

The KWS configuration selects RB_AI_MODALITY_KWS and mic gain 75. The high-level service handles capture and inference; this source does not call rb_speech_init directly.

### 4.2 Data path and processing

Register on_speech_ev via rb_ai_on_result and start, then query the active package. The callback copies an event and logs class, score and inference duration.

### 4.3 Output and coordination

Each loop reads dbfs and normalized peak via the service; every 20 ticks query rb_speech_get_snapshot to log ready, armed, inference and dropped counters.

### 4.4 Runtime behavior

UI draws keyword and up to four score bars and a 20-segment meter normalized over −60 to 0 dBFS; loop delay 100 ms.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
rb_ai_service_config_t cfg = {
    .struct_size = sizeof(cfg),
    .modality = RB_AI_MODALITY_KWS,
    .mic_gain_pct = 75,
};
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_ai_service_create()` | Create modality-specific runtime. |
| `rb_ai_get_active_package()` | Read active class catalog. |
| `rb_ai_service_get_audio_level()` | Read latest dBFS and normalized peak. |
| `rb_speech_get_snapshot()` | Get speech runtime counters. |

Further reading: [AI runtime](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai.h), [AI service](../../sdk/include/firmware-esp32-s3-dev/ai/robotos_ai_service.h), [event contract](../../sdk/docs/MODEL-EVENT-CONTRACT.md), [model provenance](../../models/README.md).

## 6. Engineering principles

Keyword spotting is classification of limited utterances, not open-ended transcription. Model-specific preprocessing is handled in the binary SDK; consult its public contract. Score and acoustic level measure different things.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Read the active model ID; use its known words (status records red/green/blue/_background for the verified deployed model). Compare silence, speech and unrelated words. Check ready, armed and drops.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

The embedded model and a persisted model may have different class lists; do not assert fixed keywords. Only four score bars are visible. Shared event copy is not a synchronized snapshot; no real-time or accuracy guarantee. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why is KWS different from transcription?
2. Why use active metadata?
3. Can loudness alone identify a keyword?

## 10. Key takeaway and next steps

The service exposes classification and diagnostics without exposing private model implementation. Continue to [Speech AI Callbacks](../17-speech-ai-callbacks/SOURCE-CODE.md) when appropriate for your board.
