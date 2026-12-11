# 12 — FreeRTOS Multitasking: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Separate acquisition, rendering and audio into cooperating FreeRTOS tasks. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. Ownership and bounded messaging help decouple tasks without unlimited buffering.

**Prerequisites:** Basic C and [Microphone Monitor](../11-microphone-monitor/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Create bounded queues"]
    N1["Sensor task priority 6"]
    N2["UI queue 16 and audio queue 4"]
    N3["UI task priority 4 and audio task priority 5"]
    N4["LCD and speaker"]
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

app_main creates a queue of 16 sensor_sample_t messages and a queue of four uint8_t alerts. Creates UI, audio, sensor tasks with stack sizes 6144/4096/4096 and priorities 4/5/6 respectively.

### 4.2 Data path and processing

sensor_task computes IMU metric abs(norm(a)−9.81) and alerts above 4.5, or mic peak/1000 and alerts above 8000 raw counts. If neither capability exists, it produces a synthetic sequence. Audio alerts are rate-limited to more than one second.

### 4.3 Output and coordination

xQueueSend uses zero wait. UI queue failure increments drops (reported in later messages); audio queue send status is ignored. UI task receives with 100 ms timeout and alone renders chart.

### 4.4 Runtime behavior

audio_task initializes output, blocks indefinitely waiting for a ping and writes four 256-frame 660 Hz chunks. Sensor task sleeps 20 ms; scheduling is not a hard real-time guarantee.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
g_ui_q = xQueueCreate(16, sizeof(sensor_sample_t));
g_audio_q = xQueueCreate(4, sizeof(uint8_t));
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `xQueueCreate()` | Allocate bounded copied-item queue. |
| `xQueueSend(q,&msg,0)` | Send without blocking; inspect return for full queue. |
| `xQueueReceive()` | Wait for an item with a timeout. |
| `xTaskCreate()` | Create a scheduled task with stack and priority. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

At a nominal 50 samples/s the 16-entry queue represents about 320 ms of arrivals; full queue rejects newest messages here. Single-owner UI avoids concurrent widget writes, but shared codec input/output still requires correct driver initialization and concurrency contracts.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Observe motion or audio alert and chart; monitor sequence and drops on screen. Contrast threshold logic with later AI examples.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Queue/task creation is not checked; audio-init ordering and shared codec access should be audited before production. Priorities do not alone guarantee deadlines. A failed audio send is not counted. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. What happens when the UI queue is full?
2. Why not render from the sensor task?
3. Why can an audio alert be dropped?

## 10. Key takeaway and next steps

Ownership and bounded messaging help decouple tasks without unlimited buffering. Continue to [Motion AI Inference](../13-motion-ai-inference/SOURCE-CODE.md) when appropriate for your board.
