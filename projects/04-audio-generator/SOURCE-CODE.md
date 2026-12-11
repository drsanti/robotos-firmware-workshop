# 04 — Audio Generator: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Synthesize sampled tones and control playback through touch. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Frequency comes from phase increment; audio hardware consumes timed frames.

**Prerequisites:** Basic C and [Button Input](../03-button-input/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Initialize codec and screen"]
    N1["Touch callback selects frequency"]
    N2["Audio task generates PCM chunk"]
    N3["Write stereo frames"]
    N4["Repeat while playing"]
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
- [Public SDK API](../../sdk/API.md): public interfaces; implementation details of prebuilt archives are outside this walkthrough.

## 4. Source code walkthrough

### 4.1 Initialization and state

SAMPLE_RATE_HZ is 16000 and CHUNK_FRAMES is 256. The four presets are 220, 440, 660 and 880 Hz; index 1 is selected initially but g_playing starts false.

### 4.2 Data path and processing

on_btn_event handles clicks only. Frequency clicks select a tone and begin playback; the fifth button toggles playing. refresh_ui_buttons synchronizes labels and styles.

### 4.3 Output and coordination

audio_task keeps phase across chunks. For each frame compute sinf(phase) × 6500, copy the signed 16-bit sample into both channels, advance phase and wrap at 2π. bsp_audio_write receives a frame count, not a byte count.

### 4.4 Runtime behavior

The main task feeds touch to buttons and flushes the display with a 15 ms delay; the audio task sleeps 20 ms while muted. Separate tasks keep touch processing independent of sample generation.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
float step = two_pi * freq / (float)SAMPLE_RATE_HZ;
int16_t s = (int16_t)(sinf(phase) * 6500.0f);
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `bsp_audio_init() / volume()` | Initialize audio and set board volume (35 in this example). |
| `bsp_audio_write(pcm, frames)` | Submit interleaved PCM frames. |
| `rb_button_set_on_event()` | Register a touch-button callback. |
| `rb_button_feed_touch()` | Pass raw touch samples to a widget. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

x[n] = A sin(2π f n / fs + φ). At 440 Hz, fs/f ≈ 36.36 samples per cycle. A chunk represents 256/16000 = 16 ms and uses 1024 bytes of stereo PCM. A=6500 is about 19.8% of signed 16-bit full scale, independent of the volume setting.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Start at 220 Hz, compare 440 and 880 Hz, then mute. Listen at a comfortable volume; observe the serial messages and button state.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Volatile flags are a simple demo handoff, not a general synchronization mechanism. Mute stops submission rather than explicitly flushing queued samples; frequency changes are applied at chunk boundaries. Return values of writes/task creation are not checked. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why is PCM interleaved?
2. What does phase continuity achieve?
3. How many samples per cycle at 880 Hz?

## 10. Key takeaway and next steps

Frequency comes from phase increment; audio hardware consumes timed frames. Continue to [Sound and Music](../05-sound-and-music/SOURCE-CODE.md) when appropriate for your board.
