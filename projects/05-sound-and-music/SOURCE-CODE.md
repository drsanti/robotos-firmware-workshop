# 05 — Sound and Music: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Compose sound from oscillator and amplitude-envelope stages. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. A signal-processing chain can combine independent DSP stages.

**Prerequisites:** Basic C and [Audio Generator](../04-audio-generator/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Touch or boot request"]
    N1["Synth task picks effect"]
    N2["VCO produces waveform"]
    N3["ADSR shapes waveform"]
    N4["PCM output"]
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

play_tone_adsr initializes VCO frequency, amplitude 0.25 and waveform shape, then ADSR attack 12 ms, decay 60 ms, sustain 0.6, release 60 ms. The two-stage chain applies oscillator then envelope.

### 4.2 Data path and processing

Calculate total sample count from RB_SFX_FS and duration; turn the gate off at 75% of the duration. Sweeps linearly interpolate frequency at every sample. The last chunk can be shorter than 256 frames.

### 4.3 Output and coordination

synth_task reads and clears g_request, then plays eight triangle-wave melody notes, a sine chime, a downward square-wave laser, or a square-wave alert. The boot code requests melody.

### 4.4 Runtime behavior

The UI callback only posts a request and updates status. Synth task owns playback; a single request variable is not a FIFO.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
const rb_sfx_stage_t chain[2] = {
    { &vco, rb_sfx_vco_apply },
    { &env, rb_sfx_adsr_apply },
};
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_sfx_vco_init() / set_freq()` | Configure oscillator and change frequency. |
| `rb_sfx_adsr_init() / gate()` | Configure amplitude contour and gate state. |
| `rb_sfx_chain() / pcm16()` | Evaluate DSP stages and convert to PCM16. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

ADSR means attack, decay, sustain, release. A waveform controls spectral content while an envelope controls amplitude over time. For a 220 ms note, gate-off at 165 ms leaves only 55 ms before output ends, shorter than the configured 60 ms release.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Compare melody, chime, laser and alert; identify pitch sweep, timbre and note sequence. Press several buttons during playback and observe request behavior.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Rapid requests can overwrite each other, status is not playback completion, and release can be truncated. No queue or polyphony is implemented. Keep listening volume comfortable. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. What is the difference between frequency and envelope?
2. Why can a square wave sound brighter?
3. What happens when a second request arrives during a note sequence?

## 10. Key takeaway and next steps

A signal-processing chain can combine independent DSP stages. Continue to [Touch Input](../06-touch-input/SOURCE-CODE.md) when appropriate for your board.
