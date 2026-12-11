# 11 — Microphone Monitor: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Compute signal amplitude statistics and visualize microphone PCM. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Signal statistics can compress a waveform into useful real-time indicators.

**Prerequisites:** Basic C and [Spirit Level](../10-spirit-level/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Check MIC and initialize audio"]
    N1["Read stereo PCM"]
    N2["Compute peak RMS dBFS"]
    N3["Update waveform history"]
    N4["Render meter"]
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

After display and capability checks, initialize audio, enable mic, set gain 75 and unmute. Allocate 256 stereo frames.

### 4.2 Data path and processing

Read got frames; take pcm[i*2], the first channel. Accumulate squares in double and use a signed 32-bit intermediate to handle −32768 safely. Compute peak and RMS; use −90 dBFS for very low or absent data.

### 4.3 Output and coordination

Every 16th frame goes into a 148-point circular display buffer; divide by 8192 and clamp for 4× visual gain. This is visual decimation, not anti-aliased resampling.

### 4.4 Runtime behavior

Normalize dBFS from −60 to 0 for the 24-segment meter, decay peak hold by 0.94 per iteration, and draw via rbgfx. Delay 20 ms after capture and display work.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
rms = (float)sqrt(sum_sq / (double)got);
dbfs = (rms > 1.0f) ? (20.0f * log10f(rms / 32768.0f)) : -90.0f;
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `bsp_audio_read(pcm,frames)` | Returns actual frame count. |
| `bsp_mic_enable() / gain() / mute()` | Configure capture path. |
| `rbgfx_line()` | Draw chronological waveform segments. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

Peak=max |x|; RMS=sqrt(sum(x²)/N); dBFS=20 log10(RMS/32768). Half-scale RMS is about −6.02 dBFS. At 16 kHz, 256 frames represent 16 ms, but elapsed loop time includes processing.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Observe quiet room versus speaking at comfortable distance. Compare transient peak with RMS; watch the peak-hold marker decay. Avoid loud sounds close to the microphone.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

dBFS is digital level, not calibrated sound pressure dB SPL. A clipped display trace need not mean PCM clipping. Actual implementation draws its own meter and waveform rather than rb_vu_t/rb_chart_t. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why use a double sum of squares?
2. Why is RMS more representative than peak for sustained sound?
3. What does −6 dBFS mean?

## 10. Key takeaway and next steps

Signal statistics can compress a waveform into useful real-time indicators. Continue to [FreeRTOS Multitasking](../12-freertos-multitasking/SOURCE-CODE.md) when appropriate for your board.
