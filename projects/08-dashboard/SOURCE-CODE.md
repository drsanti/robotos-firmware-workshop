# 08 — Dashboard: Source Code Walkthrough

[Project README](README.md) · [Learning roadmap](../../docs/LEARNING-ROADMAP.md) · [Instructor guide](../../docs/INSTRUCTOR-GUIDE.md)

**Supported board:** WS28P and ES3C28P. **Baseline:** ESP-IDF v6.1, ROBOTOS SDK 0.4.1-rc1; source reviewed at `34d22fa87f64`. This is a guided reading and observation exercise, not a requirement to edit source.

## 1. Overview and learning objectives

Visualize a user-controlled value as an instantaneous gauge and a time series. After studying this project, learners should be able to trace the path from input or initialization to output, explain the APIs below, and predict the behavior during the observation exercise. A dashboard is a projection of application data, not the data source itself.

**Prerequisites:** Basic C and [UI Widgets](../07-ui-widgets/SOURCE-CODE.md) concepts where relevant; a supported board is required for the hardware exercise.

## 2. Architecture and execution flow

```mermaid
flowchart TD
    N0["Initialize gauge chart and slider"]
    N1["Touch updates setpoint"]
    N2["Gauge reflects setpoint"]
    N3["Periodic sample enters history"]
    N4["Render dashboard"]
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

g_setpoint starts at 45. on_slider_change saves the value, immediately updates the gauge and prints a log.

### 4.2 Data path and processing

Gauge range is 0–100 with bands at 65 and 85; chart has one channel and a caller-owned 180-float history buffer. Neither is reading CPU load or a sensor.

### 4.3 Output and coordination

Every fifth loop pushes the current setpoint into the chart. The loop delays 20 ms and processes touch on each pass, so nominal history sampling is about 10 Hz, slower with render overhead.

### 4.4 Runtime behavior

The screen layout nests gauge and chart side by side, with the setpoint slider below.

**Read this code fragment in context** (excerpt from main.c, not a standalone program):

```c
if ((tick % 5u) == 0u) {
    float v = (float)g_setpoint;
    rb_chart_push_frame(&g_chart, &v, 1);
}
```

## 5. Key APIs and contracts

| API | Purpose |
| --- | --- |
| `rb_gauge_set_bands()` | Configure display thresholds. |
| `rb_chart_set_history()` | Bind caller-provided storage and frame capacity. |
| `rb_chart_push_frame()` | Append one frame of chart data. |
| `rb_slider_set_range()` | Constrain the input range. |

Further reading: [BSP header](../../sdk/include/firmware-esp32-s3-dev/bsp.h), [graphics API](../../sdk/include/firmware-esp32-s3-dev/ui/gfx.h), [widget API](../../sdk/include/firmware-esp32-s3-dev/rb_screen.h).

## 6. Engineering principles

At nominal 10 frames/s, 180 frames span about 18 seconds. This is an iteration-derived estimate, not a timestamped measurement. A gauge summarizes current value; history exposes trends.

## 7. Build, flash and observe (no source edits)

Follow the existing [project instructions](README.md) and [Getting Started](../../GETTING-STARTED.md). Open only this project directory and choose the supported board configuration. Build, flash and observe; do not erase NVS or model partitions as part of this exercise.

Move slider across 65 and 85; hold it, then move again. Compare gauge response with the slower history curve.

**Evidence to record:** board SKU, observed display/serial or host output, a changed input, corresponding output, and a short explanation. Predictions are not fresh hardware verification; consult [recorded verification status](../../docs/STATUS.md).

## 8. Pitfalls and production considerations

Load is a synthetic setpoint, not real utilization. Rendering overhead affects sampling timing; history is not durable storage. These are review/teaching observations, not changes to the example or claims of reproduced failures.

## 9. Knowledge check

1. Why are gauge and chart updated at different rates?
2. How many history frames represent 5 s nominally?
3. How would a real sensor change the data source?

## 10. Key takeaway and next steps

A dashboard is a projection of application data, not the data source itself. Continue to [IMU Monitor](../09-imu-monitor/SOURCE-CODE.md) when appropriate for your board.
